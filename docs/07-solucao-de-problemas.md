# 07 — Solução de problemas

| Sintoma | Causa provável | Solução |
|---|---|---|
| OLED apagada | Fios SDA/SCL trocados ou endereço `0x3D` | Confira GPIO21/22 e mude `OLED_ENDERECO` |
| "FEIXE AUSENTE!" ao armar | Laser desalinhado ou LDR com pouca luz (< 400 mV) | Alinhe olhando o mV na OLED; aproxime o laser |
| LDR sempre perto de 0 mV | LDR no pino errado, ou 10 kΩ no lugar do LDR | Confira o divisor: LDR no 3V3, 10 kΩ no GND |
| LDR travado em ~4095/3100 mV | GPIO34 ligado direto no 3V3 | Falta o resistor de 10 kΩ ao GND |
| Dispara sozinho | Sol ou lâmpada batendo no LDR, feixe tremendo | Tubinho preto no LDR; aumente `confirmacoes` ou `quedaRelativa` |
| Não dispara ao passar a mão | Passagem rápida demais (< 100 ms) ou queda < 35 % | Diminua `confirmacoes`; confira o mV com e sem feixe |
| Buzzer só dá um clique | Buzzer passivo | Use buzzer **ativo** de 5 V |
| Buzzer não toca | Transistor invertido ou sem GND no emissor | Confira E-B-C do 2N2222 |
| Senha certa não desarma | Entrada parcial expirou (5 s) ou `ALARME_SENHA` inválida | Digite em sequência; use só 1, 2 e 3 (a OLED mostra "SENHA INVALIDA") |
| OLED "TG falhou" | Token/chat_id errados ou sem internet | Confira `secrets.h`; veja o código HTTP no Serial |
| HTTP 401 / 404 | Token errado | Gere de novo no @BotFather |
| HTTP 400 "chat not found" | `chat_id` errado ou você não mandou mensagem ao bot | Mande uma mensagem e refaça o `getUpdates` |
| HTTP -1 | TLS ou rede | Confira o Wi-Fi 2,4 GHz; se a CA do Telegram mudou, atualize `telegram_ca.h` |
| "WiFi --" o tempo todo | Rede 5 GHz ou senha errada | Use 2,4 GHz e confira `WIFI_SSID`/`WIFI_SENHA` |
