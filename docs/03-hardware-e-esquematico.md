# 03 — Hardware e esquemático

Arquivo: [`Esquemático/remote_alarm.asc`](../Esquemático/remote_alarm.asc). Mantenha na mesma pasta os símbolos `ESP32_ALARM.asy`, `OLED_I2C.asy`, `BTN.asy` e `modelos_simulacao.lib`.

![Esquemático](prints/esquematico.png)

## Bloco a bloco

### MOD 1 — Fonte
`V1` (5 V) representa o USB e só existe na simulação. Na bancada o ESP32 é alimentado pelo cabo USB; o regulador da placa gera os 3V3.

### MOD 2 — Feixe (laser + LDR)
- `R1` + `D3` modelam o emissor (laser KY-008 ou LED com 100 Ω no 5 V: ≈ 30 mA).
- `RLDR` + `R2` (10 kΩ) formam um divisor do 3V3 para o GPIO34:

  `V(LDR) = 3,3 × 10k / (10k + RLDR)`

  | Situação | RLDR | V(LDR) |
  |---|---|---|
  | Feixe no sensor | ≈ 2 kΩ | ≈ 2,75 V |
  | Feixe cortado | ≈ 100 kΩ | ≈ 0,30 V |

- `C1` (100 nF) com os 10 kΩ forma um filtro de ≈ 160 Hz contra ruído, rápido o bastante para a amostragem de 50 Hz.
- O LDR fica no **GPIO34 (ADC1)** porque o ADC2 para de funcionar com o Wi-Fi ligado. O firmware usa `analogReadMilliVolts()` (calibração de fábrica) e atenuação de 11 dB (até ≈ 3,1 V).

### MOD 3 — Botões
`SW1` (ARMAR, GPIO4) e `SW2`…`SW4` (dígitos 1, 2, 3 nos GPIO32, 33 e 25) ligam o pino ao GND. O pull-up interno (~45 kΩ) mantém o nível alto solto. Os pinos evitam os de *strapping* (0, 2, 12, 15).

### MOD 4 — ESP32
Bloco simplificado só com os pinos usados. Saídas: GPIO26 (buzzer) e GPIO27 (LED).

### MOD 5 — Sirene e LED
- `Q1` 2N2222 funciona como chave. Corrente de base com `R3` = 1 kΩ:

  `Ib = (3,3 − 0,7) / 1k ≈ 2,6 mA`

  Com ganho mínimo ~50, o transistor aguenta > 100 mA no coletor: satura folgado para um buzzer ativo de 30–40 mA.
- `R4` (100 Ω) é só o modelo do buzzer ativo de 5 V na simulação.
- `D1` 1N4148 em antiparalelo com o buzzer segura o pico de tensão quando o transistor corta.
- `R5` (220 Ω) + `D2`: `(3,3 − 2,0) / 220 ≈ 6 mA` no LED, dentro do limite do GPIO.

### MOD 6 — OLED
SSD1306 128×64 I2C em `0x3C`, VCC no 3V3. A maioria dos módulos já tem pull-up de SDA/SCL.

## Simulação no LTspice

Diretivas na folha:

```
.include modelos_simulacao.lib
.op
.step param RLDR list 2k 100k
```

Abra o `.asc`, clique em **Run** e veja no painel de ponto de operação `V(ldr)` nos dois passos (feixe presente e cortado). O modelo do ESP32 deixa as saídas BUZ e LED em nível alto (situação "disparado"), então dá para conferir a tensão no coletor de `Q1` perto de 0,1 V (saturado) e a corrente no LED.

Para validar sem abrir a interface: `LTspice.exe -b remote_alarm.asc` gera `remote_alarm.log`.

## Conferência do desenho

```bash
python tools/asc_render.py "Esquemático/remote_alarm.asc" -o docs/prints/esquematico.png
```

Deve terminar com `0 erro(s), 0 aviso(s)`.
