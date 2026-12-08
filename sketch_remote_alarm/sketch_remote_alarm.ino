/*
 * Estação de Alarme com Notificação Remota — ESP32 + LDR + OLED + Telegram
 * Autor: Felipe Grolla
 *
 * Um feixe de luz (laser/LED) aponta para um LDR. Ao armar, o ESP32 espera 10 s
 * (delay de saída), mede a linha de base do LDR e passa a vigiar: queda brusca e
 * sustentada da leitura = alguém cortou o feixe -> sirene + alerta no Telegram.
 *
 *   GPIO34 <- divisor LDR (3V3 - LDR - nó - 10k - GND)   [ADC1_CH6, só entrada]
 *   GPIO4  <- botão ARMAR   (outro lado no GND, INPUT_PULLUP)
 *   GPIO32 <- botão "1"     GPIO33 <- botão "2"     GPIO25 <- botão "3"
 *   GPIO26 -> 1k -> base do 2N2222 (buzzer ativo 5 V no coletor, diodo 1N4148)
 *   GPIO27 -> 220R -> LED vermelho -> GND
 *   GPIO21 -> SDA da OLED          GPIO22 -> SCL da OLED (0x3C)
 *
 * Lógica testável fica em .h/.cpp sem Arduino.h (fsm_alarme, detector_feixe,
 * senha, sinalizacao, mensagens, debounce) com testes em tests/. Este .ino só
 * cuida de hardware, rede e desenho.
 * Credenciais: copie secrets_example.h para secrets.h e preencha.
 */

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "secrets.h"
#include "telegram_ca.h"
#include "debounce.h"
#include "fsm_alarme.h"
#include "detector_feixe.h"
#include "senha.h"
#include "sinalizacao.h"
#include "mensagens.h"

#define OLED_LARGURA   128
#define OLED_ALTURA     64
#define OLED_ENDERECO 0x3C

const uint8_t PIN_SDA    = 21;
const uint8_t PIN_SCL    = 22;
const uint8_t PIN_LDR    = 34;
const uint8_t PIN_ARMAR  = 4;
const uint8_t PIN_DIG[3] = {32, 33, 25};  // botões dos dígitos '1', '2', '3'
const uint8_t PIN_BUZZER = 26;
const uint8_t PIN_LED    = 27;

#define WIFI_RETRY_MS  10000UL
#define AMOSTRA_MS        20UL   // 50 Hz no LDR
#define FRAME_MS         100UL
#define MSG_TAM          256
#define TG_TENTATIVAS      3
#define TG_ESPERA_MS    5000UL

Adafruit_SSD1306 display(OLED_LARGURA, OLED_ALTURA, &Wire, -1);

Debounce btnArmar(40, true);
Debounce btnDig[3] = {Debounce(40, true), Debounce(40, true), Debounce(40, true)};

AlarmeFSM     fsm;      // saída 10 s, sirene 120 s (ConfigAlarme padrão)
DetectorFeixe detector; // ConfigDetector padrão
Senha         senha(ALARME_SENHA, 3, 5000);

uint32_t ultimaTentativaWiFi = 0;
uint32_t ultimaAmostra       = 0;
uint32_t ultimoFrame         = 0;

// Mensagem rápida no rodapé da OLED (ex. "senha errada").
char     aviso[24] = "";
uint32_t avisoAte  = 0;

// ---- Telegram em uma task separada: HTTPS leva 1-3 s e não pode travar a sirene ----
struct MsgTelegram { char texto[MSG_TAM]; };
QueueHandle_t filaTelegram;
volatile bool tgUltimoOk    = false;
volatile bool tgJaEnviou    = false;
volatile uint16_t tgPendentes = 0;

void mostraAviso(const char* txt, uint32_t ms = 2000) {
  strncpy(aviso, txt, sizeof aviso - 1);
  aviso[sizeof aviso - 1] = '\0';
  avisoAte = millis() + ms;
}

bool postTelegram(const char* texto) {
  static char corpo[MSG_TAM * 3 + 64];
  static char codificado[MSG_TAM * 3 + 1];
  if (urlEncode(texto, codificado, sizeof codificado) == 0) return false;
  snprintf(corpo, sizeof corpo, "chat_id=%s&text=%s", TELEGRAM_CHAT_ID, codificado);

  WiFiClientSecure cliente;
  cliente.setCACert(TELEGRAM_ROOT_CA);
  cliente.setTimeout(10);
  HTTPClient http;
  http.setConnectTimeout(8000);
  http.setTimeout(8000);
  if (!http.begin(cliente, "https://api.telegram.org/bot" TELEGRAM_TOKEN "/sendMessage")) return false;
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");
  const int codigo = http.POST((uint8_t*)corpo, strlen(corpo));
  http.end();
  Serial.printf("[telegram] HTTP %d\n", codigo);
  return codigo == 200;
}

void taskTelegram(void*) {
  MsgTelegram msg;
  for (;;) {
    if (xQueueReceive(filaTelegram, &msg, portMAX_DELAY) != pdTRUE) continue;
    bool ok = false;
    for (int tentativa = 0; tentativa < TG_TENTATIVAS && !ok; tentativa++) {
      while (WiFi.status() != WL_CONNECTED) vTaskDelay(pdMS_TO_TICKS(1000));  // segura até a rede voltar
      ok = postTelegram(msg.texto);
      if (!ok) vTaskDelay(pdMS_TO_TICKS(TG_ESPERA_MS));
    }
    tgUltimoOk = ok;
    tgJaEnviou = true;
    tgPendentes = uxQueueMessagesWaiting(filaTelegram);
  }
}

void enfileiraAlerta(Acao acao) {
  MsgTelegram msg;
  if (!formataAlerta(msg.texto, sizeof msg.texto, acao, ALARME_LOCAL, fsm.disparos(), millis() / 1000)) return;
  if (xQueueSend(filaTelegram, &msg, 0) != pdTRUE) Serial.println(F("[telegram] fila cheia, alerta descartado"));
  tgPendentes = uxQueueMessagesWaiting(filaTelegram);
}

// ---- Wi-Fi não bloqueante: tenta de novo a cada WIFI_RETRY_MS, nunca trava o loop ----
void garantirWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;
  if (ultimaTentativaWiFi != 0 && millis() - ultimaTentativaWiFi < WIFI_RETRY_MS) return;
  ultimaTentativaWiFi = millis();
  WiFi.disconnect();
  WiFi.begin(WIFI_SSID, WIFI_SENHA);
}

// ---- Executa a ação devolvida pela FSM (o "lado hardware" de cada transição) ----
void executa(Acao acao) {
  if (acao == Acao::NENHUMA) return;
  Serial.printf("[fsm] %s -> %s\n", nomeAcao(acao), nomeEstado(fsm.estado()));
  switch (acao) {
    case Acao::INICIAR_SAIDA:   senha.reinicia(); break;
    case Acao::CALIBRAR:        detector.iniciaCalibracao(); break;
    case Acao::VIGIAR:          mostraAviso("vigiando feixe"); break;
    case Acao::ABORTAR_ARMACAO: detector.para(); mostraAviso("FEIXE AUSENTE!", 4000); break;
    case Acao::DISPARAR:
    case Acao::REDISPARAR:      senha.limpaEntrada(); break;
    case Acao::SILENCIAR:       break;
    case Acao::DESARMAR:        detector.para(); senha.reinicia(); mostraAviso("desarmado"); break;
    default: break;
  }
  enfileiraAlerta(acao);  // só as ações com mensagem viram alerta (ver mensagens.cpp)
}

void processaBotoes(uint32_t agora) {
  btnArmar.atualiza(digitalRead(PIN_ARMAR), agora);
  if (btnArmar.pressionou()) executa(fsm.processa(Evento::ARMAR, agora));

  for (uint8_t i = 0; i < 3; i++) {
    btnDig[i].atualiza(digitalRead(PIN_DIG[i]), agora);
    if (!btnDig[i].pressionou() || fsm.estado() == Estado::DESARMADO) continue;
    switch (senha.digito((char)('1' + i), agora)) {
      case Senha::Resultado::CORRETA:   executa(fsm.processa(Evento::SENHA_OK, agora)); break;
      case Senha::Resultado::ERRADA:    mostraAviso("senha errada"); break;
      case Senha::Resultado::BLOQUEADA: mostraAviso("BLOQUEADO!"); executa(fsm.processa(Evento::SENHA_BLOQUEADA, agora)); break;
      default: break;
    }
  }
  senha.tick(agora);
}

void amostraLDR(uint32_t agora) {
  if (agora - ultimaAmostra < AMOSTRA_MS) return;
  ultimaAmostra = agora;
  const uint16_t mv = analogReadMilliVolts(PIN_LDR);  // calibração eFuse do ADC
  switch (detector.amostra(mv)) {
    case DetectorFeixe::Saida::CALIBRADO:        executa(fsm.processa(Evento::CALIBRADO, agora)); break;
    case DetectorFeixe::Saida::FALHA_CALIBRACAO: executa(fsm.processa(Evento::FALHA_CALIBRACAO, agora)); break;
    case DetectorFeixe::Saida::INTRUSAO:         executa(fsm.processa(Evento::INTRUSAO, agora)); break;
    default: break;
  }
}

void atualizaSaidas(uint32_t agora) {
  const Sinais s = calculaSinais(fsm.estado(), fsm.msNoEstado(agora), fsm.restanteMs(agora));
  digitalWrite(PIN_LED, s.led ? HIGH : LOW);
  digitalWrite(PIN_BUZZER, s.buzzer ? HIGH : LOW);
}

void desenhar(uint32_t agora) {
  display.clearDisplay();
  display.setTextColor(WHITE);

  // Linha 1: Wi-Fi e Telegram
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print(WiFi.status() == WL_CONNECTED ? "WiFi ok" : "WiFi --");
  display.setCursor(64, 0);
  if (tgPendentes) display.printf("TG fila %u", (unsigned)tgPendentes);
  else if (tgJaEnviou) display.print(tgUltimoOk ? "TG ok" : "TG falhou");
  else display.print("TG -");

  // Estado em destaque
  display.setTextSize(2);
  display.setCursor(0, 12);
  display.print(fsm.estado() == Estado::ARMADO && fsm.calibrando() ? "CALIBRA" : nomeEstado(fsm.estado()));

  display.setTextSize(1);
  display.setCursor(0, 32);
  switch (fsm.estado()) {
    case Estado::SAIDA:
      display.printf("Armando em %lus", (unsigned long)((fsm.restanteMs(agora) + 999) / 1000));
      break;
    case Estado::DISPARADO:
      display.printf("Sirene: %lus  #%u", (unsigned long)((fsm.restanteMs(agora) + 999) / 1000), (unsigned)fsm.disparos());
      break;
    case Estado::SILENCIADO:
      display.printf("Disparos: %u", (unsigned)fsm.disparos());
      break;
    default:
      display.printf("LDR %u mV", (unsigned)(detector.ultimaMv() ? detector.ultimaMv() : analogReadMilliVolts(PIN_LDR)));
      break;
  }

  // Barra do LDR com marca do limiar (só vigiando)
  if (detector.fase() == DetectorFeixe::Fase::VIGIANDO) {
    const int largura = constrain((int)detector.ultimaMv() * 128 / 3300, 0, 128);
    const int limiar  = constrain((int)detector.limiarMv() * 128 / 3300, 0, 127);
    display.drawRect(0, 42, 128, 6, WHITE);
    display.fillRect(0, 42, largura, 6, WHITE);
    display.drawFastVLine(limiar, 40, 10, detector.interrompido() ? WHITE : INVERSE);
  }

  // Rodapé: senha sendo digitada ou aviso
  display.setCursor(0, 54);
  if ((int32_t)(avisoAte - agora) > 0) {  // seguro no overflow do millis()
    display.print(aviso);
  } else if (senha.digitados() > 0) {
    display.print("Senha: ");
    for (uint8_t i = 0; i < senha.digitados(); i++) display.print('*');
  } else if (fsm.estado() == Estado::DESARMADO) {
    display.print("ARMAR p/ ativar");
  } else {
    display.print("Senha p/ desarmar");
  }
  display.display();
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_ARMAR, INPUT_PULLUP);
  for (uint8_t p : PIN_DIG) pinMode(p, INPUT_PULLUP);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_BUZZER, LOW);
  digitalWrite(PIN_LED, LOW);
  analogSetPinAttenuation(PIN_LDR, ADC_11db);  // faixa até ~3,1 V

  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ENDERECO)) {
    Serial.println(F("OLED nao encontrada (confira fios e endereco)."));
  }
  display.clearDisplay();
  display.display();

  if (!senha.valida()) {
    Serial.println(F("ALARME_SENHA invalida: use 1 a 8 digitos so com 1, 2 e 3."));
    mostraAviso("SENHA INVALIDA", 60000);
  }

  filaTelegram = xQueueCreate(6, sizeof(MsgTelegram));
  xTaskCreatePinnedToCore(taskTelegram, "telegram", 8192, nullptr, 1, nullptr, 0);

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
}

void loop() {
  const uint32_t agora = millis();
  garantirWiFi();
  processaBotoes(agora);
  amostraLDR(agora);
  executa(fsm.tick(agora));
  atualizaSaidas(agora);

  if (agora - ultimoFrame >= FRAME_MS) {
    ultimoFrame = agora;
    desenhar(agora);
  }
}
