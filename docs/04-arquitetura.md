# 04 — Arquitetura do firmware

## Divisão

Toda decisão fica em `.h/.cpp` em **C++ puro, sem `Arduino.h`**, com o tempo entrando como parâmetro (`millis()` no firmware, número fixo nos testes). O `.ino` só lê pinos, chama a lógica, executa a ação devolvida e desenha.

| Arquivo | Papel |
|---|---|
| `fsm_alarme.h/.cpp` | Máquina de estados + **tabela de transições** |
| `detector_feixe.h/.cpp` | Calibração da linha de base, limiar relativo, confirmação, deriva |
| `senha.h/.cpp` | Senha por botões, timeout, bloqueio, comparação em tempo constante |
| `sinalizacao.h/.cpp` | Padrões de LED e buzzer por estado |
| `mensagens.h/.cpp` | Texto dos alertas, `urlEncode`, duração formatada |
| `debounce.h/.cpp` | Debounce dos botões |
| `telegram_ca.h` | CA raiz do api.telegram.org |
| `sketch_remote_alarm.ino` | Pinos, ADC, Wi-Fi, task do Telegram, OLED |

## Máquina de estados

Estados: `DESARMADO`, `SAIDA`, `ARMADO`, `DISPARADO`, `SILENCIADO`. Eventos: `ARMAR`, `SENHA_OK`, `SENHA_BLOQUEADA`, `FIM_SAIDA`, `CALIBRADO`, `FALHA_CALIBRACAO`, `INTRUSAO`, `FIM_SIRENE`.

```cpp
const Transicao TABELA_TRANSICOES[] = {
    {Estado::DESARMADO,  Evento::ARMAR,            Estado::SAIDA,      Acao::INICIAR_SAIDA},
    {Estado::SAIDA,      Evento::FIM_SAIDA,        Estado::ARMADO,     Acao::CALIBRAR},
    {Estado::ARMADO,     Evento::INTRUSAO,         Estado::DISPARADO,  Acao::DISPARAR},
    {Estado::DISPARADO,  Evento::FIM_SIRENE,       Estado::SILENCIADO, Acao::SILENCIAR},
    // ... 13 transições no total
};
```

- `processa(evento, agora)` procura a linha (estado atual, evento). Achou: muda de estado e devolve a **ação**. Não achou: devolve `NENHUMA` (evento ignorado).
- `tick(agora)` gera os eventos de tempo (`FIM_SAIDA` em 10 s, `FIM_SIRENE` em 120 s), com aritmética sem sinal segura no overflow do `millis()`.
- Durante a calibração `INTRUSAO` é ignorada; `CALIBRADO`/`FALHA_CALIBRACAO` só valem se uma calibração foi pedida.
- O `.ino` faz o lado físico da ação em `executa()`: `CALIBRAR` → `detector.iniciaCalibracao()`, `DESARMAR` → para o detector e zera a senha, e toda ação com mensagem vai para a fila do Telegram.

## Detector de feixe

```
calibração (25 amostras, ~0,5 s)  →  base = média        (base < 400 mV = feixe ausente → FALHA_CALIBRACAO)
vigiando a 50 Hz                  →  limiar = base × (1 − 0,35)
leitura < limiar por 5 amostras   →  INTRUSAO (uma vez por interrupção)
leitura normal                    →  base += 0,002 × (leitura − base)
feixe de volta por 10 amostras    →  RESTAURADO (libera a próxima INTRUSAO)
```

Os parâmetros ficam em `ConfigDetector`. A base só se move quando a leitura está acima do limiar, então um corte de feixe não "puxa" a referência para baixo.

## Senha

`Senha senha(ALARME_SENHA, 3, 5000)`: 1 a 8 dígitos `'1'..'3'`, confere sozinha quando atinge o tamanho, descarta entrada parcial após 5 s sem tecla e devolve `BLOQUEADA` no 3º erro seguido (o `.ino` manda `SENHA_BLOQUEADA` para a FSM). A comparação percorre todos os dígitos com XOR, em tempo constante.

## Telegram

- `formataAlerta()` monta o texto; `urlEncode()` codifica para `application/x-www-form-urlencoded`.
- `enfileiraAlerta()` põe a mensagem numa **fila FreeRTOS** (6 posições) sem bloquear.
- `taskTelegram` roda no **núcleo 0**: espera o Wi-Fi, faz `POST https://api.telegram.org/bot<TOKEN>/sendMessage` com `WiFiClientSecure` + `HTTPClient`, até 3 tentativas com 5 s de intervalo.
- O TLS é validado com a CA **Go Daddy Root Certificate Authority - G2** (`telegram_ca.h`, válida até 2037). Nada de `setInsecure()`.

## Loop principal

```cpp
void loop() {
  const uint32_t agora = millis();
  garantirWiFi();          // reconexão a cada 10 s, sem bloquear
  processaBotoes(agora);   // debounce, ARMAR, dígitos da senha
  amostraLDR(agora);       // 50 Hz, detector -> eventos
  executa(fsm.tick(agora));
  atualizaSaidas(agora);   // LED e buzzer conforme o estado
  if (agora - ultimoFrame >= FRAME_MS) { ultimoFrame = agora; desenhar(agora); }
}
```

Sem `delay()`: o HTTPS (1–3 s) fica todo na task, e a sirene continua tocando enquanto a mensagem sai.
