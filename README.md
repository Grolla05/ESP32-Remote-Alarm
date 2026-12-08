<div align="center">

# 🚨 Estação de Alarme com Notificação Remota

**Alarme de feixe de luz com ESP32: um laser aponta para um LDR, a máquina de estados decide quando disparar e o celular recebe o alerta no Telegram**

[![Arduino](https://img.shields.io/badge/Arduino-ESP32-00979D?style=for-the-badge&logo=Arduino&logoColor=white)](https://www.arduino.cc/)
[![C++](https://img.shields.io/badge/C%2B%2B-00599C?style=for-the-badge&logo=c%2B%2B&logoColor=white)](https://isocpp.org/)
[![Telegram](https://img.shields.io/badge/Telegram-Bot%20API-26A5E4?style=for-the-badge&logo=telegram&logoColor=white)](https://core.telegram.org/bots/api)
[![CI](https://github.com/Grolla05/ESP32-Remote-Alarm/actions/workflows/ci.yml/badge.svg)](https://github.com/Grolla05/ESP32-Remote-Alarm/actions/workflows/ci.yml)
[![MIT License](https://img.shields.io/badge/License-MIT-green.svg?style=for-the-badge)](https://choosealicense.com/licenses/mit/)

</div>

---

> **Status:** 🟡 software pronto. Firmware, esquemático e **54 testes automatizados** da lógica estão prontos, e o CI compila o firmware para ESP32 a cada push. **Falta só** montar o circuito com base no esquemático LTspice e testar na placa. Os pontos a conferir estão em [Limitações](#️-segurança-e-limitações).

## 📋 Descrição

A **Estação de Alarme** é a evolução do clássico alarme com LDR. Um feixe de luz (módulo laser ou LED de alto brilho) fica apontado para um **LDR**; quando alguém passa, a luz no sensor cai de uma vez e o ESP32 percebe. Em vez de um simples "se escureceu, apita", o firmware segue uma **máquina de estados formal**: **Desarmado → Armado (com 10 s de saída) → Disparado → Silenciado**.

Ao disparar, o buzzer (acionado por um transistor) toca a sirene, o LED pisca rápido, a OLED mostra o que está acontecendo e um **alerta chega no Telegram por HTTPS**, com o certificado do servidor validado de verdade. Para desarmar é preciso digitar uma **senha simples** nos três botões de dígito; três erros seguidos com o alarme armado são tratados como sabotagem e disparam a sirene.

O sensor não usa um limiar fixo: ao armar, o firmware **mede a linha de base** do LDR, dispara só com uma **queda relativa** (35% abaixo da base) que dure **5 amostras seguidas**, e deixa a base acompanhar devagar a luz ambiente. Assim o entardecer ou uma lâmpada acesa no cômodo não viram falso alarme.

---

## ⚙️ Componentes Utilizados

| Quantidade | Componente | Especificação |
|:---:|---|---|
| 1x | ESP32 DevKit | ESP32-WROOM-32, Wi-Fi 2,4 GHz |
| 1x | Display OLED SSD1306 | 128×64, I2C (GPIO21 = SDA, GPIO22 = SCL), endereço `0x3C` |
| 1x | LDR | GL5528 (ou similar), sensor do feixe |
| 1x | Emissor do feixe | Módulo laser KY-008 (5 V) ou LED de alto brilho + resistor 100 Ω |
| 1x | Resistor 10 kΩ | Divisor com o LDR |
| 1x | Capacitor 100 nF | Filtro no GPIO34 |
| 1x | Transistor NPN 2N2222 | Chave do buzzer |
| 1x | Buzzer ativo 5 V | Sirene |
| 1x | Diodo 1N4148 | Proteção em antiparalelo com o buzzer |
| 1x | Resistor 1 kΩ | Base do transistor |
| 1x | LED vermelho + resistor 220 Ω | Indicação de estado |
| 4x | Push buttons | ARMAR, dígito 1, dígito 2, dígito 3 |
| — | Jumpers, protoboard, cabo USB, fonte 5 V | — |

---

## 🔌 Pinagem

```
ESP32 DevKit
├── GPIO34 ← nó do divisor LDR / 10 kΩ (+100 nF ao GND)   [ADC1, só entrada]
├── GPIO4  ← botão ARMAR        [INPUT_PULLUP, outro terminal em GND]
├── GPIO32 ← botão dígito "1"   [INPUT_PULLUP]
├── GPIO33 ← botão dígito "2"   [INPUT_PULLUP]
├── GPIO25 ← botão dígito "3"   [INPUT_PULLUP]
├── GPIO26 → 1 kΩ → base do 2N2222 (buzzer 5 V no coletor, emissor no GND)
├── GPIO27 → 220 Ω → LED vermelho → GND
├── GPIO21 ↔ SDA da OLED
├── GPIO22 → SCL da OLED
├── 3V3    → VCC da OLED e topo do LDR
├── VIN    → +5 V do buzzer e do laser
└── GND    → GND comum
```

O LDR fica no **GPIO34 (ADC1)** de propósito: o ADC2 do ESP32 para de funcionar quando o Wi-Fi está ligado. Botões e saídas evitam os pinos de *strapping* (0, 2, 12 e 15).

---

## 🖼️ Esquemático

O arquivo `Esquemático/remote_alarm.asc` abre no **LTspice** e traz o esquema dividido em módulos (alimentação, feixe, botões, ESP32, sirene/LED e OLED), ligados por rótulos de rede (`LDR`, `ARM`, `D1`…`D3`, `BUZ`, `LED`, `SDA`, `SCL`, `V33`: mesmo nome = mesmo fio), com uma legenda "COMO MONTAR" na própria folha. O ESP32, a OLED e os botões são símbolos próprios (`.asy`) e a simulação usa modelos simplificados (`modelos_simulacao.lib`); **mantenha todos esses arquivos na mesma pasta** `Esquemático/`.

A simulação (`.op` com `.step param RLDR list 2k 100k`) mostra os dois casos do sensor: **feixe presente** (LDR ≈ 2 kΩ → ≈ 2,7 V no GPIO34) e **feixe cortado** (LDR ≈ 100 kΩ → ≈ 0,3 V), além do transistor saturado com o buzzer ligado.

Coloque as fotos e capturas do projeto em `circuit_images/` (por exemplo `image_simulador.png` e `Circuito_real.jpg`).

---

## 🔁 Máquina de Estados

```mermaid
stateDiagram-v2
    [*] --> DESARMADO
    DESARMADO --> SAIDA: ARMAR
    SAIDA --> DESARMADO: senha correta
    SAIDA --> ARMADO: 10 s (calibra a linha de base)
    ARMADO --> ARMADO: CALIBRADO (passa a vigiar)
    ARMADO --> DESARMADO: feixe ausente na calibração
    ARMADO --> DISPARADO: INTRUSAO / 3 senhas erradas
    ARMADO --> DESARMADO: senha correta
    DISPARADO --> SILENCIADO: 120 s de sirene
    DISPARADO --> DESARMADO: senha correta
    SILENCIADO --> DISPARADO: nova intrusão / 3 senhas erradas
    SILENCIADO --> DESARMADO: senha correta
```

| Estado | LED | Buzzer | OLED | Telegram |
|---|---|---|---|---|
| **DESARMADO** | apagado | mudo | leitura do LDR em mV | — |
| **SAIDA** | pisca 1 Hz | bipe a cada 1 s, acelera nos últimos 3 s | contagem "Armando em Ns" | — |
| **ARMADO** | piscada curta a cada 2 s | mudo | barra do LDR com a marca do limiar | 🛡 alarme armado |
| **DISPARADO** | pisca 5 Hz | sirene intermitente | tempo de sirene e nº do disparo | 🚨 alarme disparado |
| **SILENCIADO** | pisca 1 Hz | mudo | disparos | 🔕 sirene silenciada |

Toda a máquina mora numa **tabela de transições** em `fsm_alarme.cpp` (estado de origem + evento → destino + ação). Evento que não está na tabela para o estado atual é simplesmente ignorado, e a ação devolvida (`CALIBRAR`, `DISPARAR`, `DESARMAR`…) é o que o `.ino` executa no hardware.

---

## 💻 Como Funciona

### Detector de intrusão

```
calibração (25 amostras, ~0,5 s)  →  base = média        (base < 400 mV = feixe desalinhado → aborta)
vigiando a 50 Hz                  →  limiar = base × 0,65
leitura < limiar por 5 amostras   →  INTRUSAO (uma vez por interrupção)
leitura normal                    →  base += 0,002 × (leitura − base)   (segue a luz ambiente)
```

A leitura usa `analogReadMilliVolts()` (calibração de fábrica do ADC) e o detector só gera outro evento depois que o feixe ficar restaurado por 10 amostras seguidas.

### Senha

Os botões **1**, **2** e **3** formam uma senha de 1 a 8 dígitos (`ALARME_SENHA`, padrão `1231`, **troque!**). A conferência é automática quando a quantidade de dígitos bate, em tempo constante; uma entrada pela metade é descartada após 5 s sem tecla, e **3 erros seguidos** viram o evento `SENHA_BLOQUEADA`.

### Alerta no Telegram

```
ESP32 ──HTTPS──► api.telegram.org/bot<TOKEN>/sendMessage
       POST chat_id=<ID>&text=<mensagem codificada>
       TLS validado com a CA raiz "Go Daddy Root Certificate Authority - G2" (telegram_ca.h)
```

O envio roda numa **task do FreeRTOS no núcleo 0**, alimentada por uma fila: o HTTPS leva de 1 a 3 s, e a sirene, os botões e o sensor no `loop()` não podem travar esperando a rede. Sem Wi-Fi o alarme continua funcionando localmente, a mensagem fica na fila e é enviada (até 3 tentativas) quando a conexão voltar.

---

## 🧪 Testes e CI

Toda a lógica de decisão está fora do `.ino`, em C++ puro, com o tempo entrando como parâmetro. Assim ela roda no PC, sem placa, com o framework **Unity** vendorizado em `tests/vendor/`:

```bash
make -C tests            # Linux / macOS / CI
mingw32-make -C tests    # Windows (MSYS2 UCRT64)
```

| Arquivo | Testes | O que cobre |
|---|:---:|---|
| `tests/test_fsm.cpp` | 20 | Cada transição da tabela, delay de saída exato (10 s), intrusão ignorada durante saída e calibração, falha de calibração, sirene silenciando em 120 s, redisparo, senha desarmando de todos os estados ativos, bloqueio por senha, overflow do `millis()`, tabela sem transições duplicadas |
| `tests/test_detector.cpp` | 11 | Média da calibração e limiar relativo, feixe ausente, confirmação por N amostras, quedas curtas e pequenas ignoradas, base seguindo o entardecer, um evento por interrupção, restauração com histerese |
| `tests/test_senha.cpp` | 8 | Código válido/inválido, acerto, erro, bloqueio após 3 erros, dígito inválido, timeout da entrada parcial |
| `tests/test_sinalizacao_mensagens.cpp` | 10 | Padrões de LED/buzzer por estado, texto dos alertas, duração formatada, `urlEncode` (UTF-8 e buffer pequeno) |
| `tests/test_debounce.cpp` | 5 | Debounce dos botões, inclusive no overflow do `millis()` |

O **GitHub Actions** (`.github/workflows/ci.yml`) roda a suíte e compila o firmware com `arduino-cli compile --profile ci` (core ESP32 3.1.1 e bibliotecas com versão fixa em `sketch_remote_alarm/sketch.yaml`) em todo push e pull request.

---

## 🗂️ Estrutura dos Arquivos

```
remote_alarm/
├── README.md                          # Esta documentação
├── post_linkedin.txt                  # Rascunho de post
├── .gitignore                         # Ignora secrets.h e artefatos de teste
├── .github/
│   ├── workflows/ci.yml               # Testes + compilação do firmware
│   └── PULL_REQUEST_TEMPLATE.md
├── Esquemático/
│   ├── remote_alarm.asc               # Esquema (LTspice)
│   ├── ESP32_ALARM.asy, OLED_I2C.asy  # Símbolos do ESP32 e da OLED
│   ├── BTN.asy                        # Símbolo do botão
│   └── modelos_simulacao.lib          # Modelos simplificados p/ simulação
├── sketch_remote_alarm/
│   ├── sketch_remote_alarm.ino        # Firmware (hardware, rede e desenho)
│   ├── fsm_alarme.h / .cpp            # Máquina de estados + tabela de transições
│   ├── detector_feixe.h / .cpp        # Linha de base, limiar relativo, confirmação
│   ├── senha.h / .cpp                 # Senha por botões
│   ├── sinalizacao.h / .cpp           # Padrões de LED e buzzer
│   ├── mensagens.h / .cpp             # Texto dos alertas + urlEncode
│   ├── debounce.h / .cpp              # Debounce dos botões
│   ├── telegram_ca.h                  # CA raiz do api.telegram.org
│   ├── sketch.yaml                    # Core e bibliotecas fixados (CI)
│   ├── secrets_example.h              # Modelo das credenciais (versionado)
│   └── secrets.h                      # Suas credenciais (NÃO versionado)
├── tests/
│   ├── test_fsm.cpp, test_detector.cpp, test_senha.cpp
│   ├── test_sinalizacao_mensagens.cpp, test_debounce.cpp
│   ├── vendor/unity/                  # Unity (single-file)
│   └── Makefile
└── circuit_images/                    # Fotos e capturas da montagem
```

---

## 🚀 Como Usar

1. **Instale o suporte ao ESP32** na Arduino IDE (Gerenciador de Placas → `esp32` da Espressif, versão 3.x).
2. **Instale as bibliotecas** pelo Gerenciador de Bibliotecas: `Adafruit GFX Library`, `Adafruit SSD1306` e `Adafruit BusIO`. As versões testadas estão em `sketch_remote_alarm/sketch.yaml`.
3. **Crie o bot do Telegram:** fale com o [@BotFather](https://t.me/BotFather), use `/newbot` e guarde o token. Mande qualquer mensagem para o bot e abra `https://api.telegram.org/bot<TOKEN>/getUpdates` para descobrir o seu `chat_id`.
4. **Monte o circuito** conforme a pinagem e o esquemático.
5. **Preencha as credenciais:** copie `sketch_remote_alarm/secrets_example.h` para `secrets.h` (mesma pasta) e informe Wi-Fi 2,4 GHz, token, `chat_id`, a **sua senha** (só dígitos 1, 2 e 3) e o nome do local. Esse arquivo está no `.gitignore`; **nunca** suba-o para o GitHub.
6. **Abra o sketch** `sketch_remote_alarm/sketch_remote_alarm.ino`, selecione `ESP32 Dev Module` e a porta COM, e faça upload (`Ctrl+U`).
7. **Alinhe o feixe:** desarmado, a OLED mostra o LDR em mV. Com o laser no LDR o valor deve ficar bem acima de 400 mV (idealmente > 1500 mV); cortando o feixe, deve cair para perto de zero.
8. **Teste:** aperte ARMAR, saia em 10 s, passe pelo feixe e confira a sirene e a mensagem no Telegram. Digite a senha para desarmar.

---

## ⚠️ Segurança e Limitações

* **Credenciais:** senha do Wi-Fi, token do bot e senha de desarme ficam só em `secrets.h`. O repositório é público.
* **Projeto didático:** não é um sistema de segurança certificado. Quem desligar a alimentação desliga o alarme (não há bateria nem aviso de "sumiço" do dispositivo).
* **Senha simples:** 3 botões e até 8 dígitos dão no máximo 6.561 combinações; o bloqueio após 3 erros dispara a sirene, mas a senha não é forte.
* **Luz ambiente:** sol direto no LDR pode saturar o sensor e esconder o feixe. Use um tubinho preto na frente do LDR para ele "enxergar" só o laser.
* **Certificado do Telegram:** a CA raiz embutida vale até 2037; se o Telegram mudar de emissora antes disso, atualize `telegram_ca.h` (o OLED mostra `TG falhou`).
* **Não testado na placa:** limiares (`quedaRelativa`, `confirmacoes`, `baseMinimaMv`) foram escolhidos no papel e podem precisar de ajuste com o LDR e o laser reais.
* **Wi-Fi:** o ESP32 só conecta em 2,4 GHz.

---

## 🔧 Personalização

* **Delay de saída e tempo de sirene:** `saidaMs` e `sireneMs` em `ConfigAlarme` (`fsm_alarme.h`).
* **Sensibilidade do feixe:** `quedaRelativa`, `confirmacoes`, `restauracoes`, `baseMinimaMv` e `alphaDeriva` em `ConfigDetector` (`detector_feixe.h`).
* **Senha:** `ALARME_SENHA` em `secrets.h`; tentativas e timeout no construtor `Senha senha(ALARME_SENHA, 3, 5000)`.
* **Padrões de LED/sirene:** `sinalizacao.cpp`.
* **Texto dos alertas:** `mensagens.cpp`.
* **Pinos:** `PIN_LDR`, `PIN_ARMAR`, `PIN_DIG`, `PIN_BUZZER`, `PIN_LED`.
* Depois de mexer na lógica, rode `make -C tests`.
* **Próximos passos:** delay de entrada, comandos pelo Telegram (`/status`, `/armar`) e bateria com aviso de queda de energia.

*Desenvolvido por Felipe Grolla*
