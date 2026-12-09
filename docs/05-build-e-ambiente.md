# 05 — Build e ambiente

## Arduino IDE

1. **Placa:** Gerenciador de Placas → `esp32` da Espressif, **versão 3.x** (o CI usa a 3.1.1). Selecione *ESP32 Dev Module*.
2. **Bibliotecas** (Gerenciador de Bibliotecas), com as versões do `sketch_remote_alarm/sketch.yaml`:

| Biblioteca | Versão |
|---|---|
| Adafruit GFX Library | 1.11.11 |
| Adafruit SSD1306 | 2.5.13 |
| Adafruit BusIO | 1.16.2 |

`WiFi`, `WiFiClientSecure` e `HTTPClient` vêm com o core.

3. **Partição:** a padrão (*Default 4MB with spiffs*) serve.

## Bot do Telegram

1. No Telegram, fale com o **@BotFather**, mande `/newbot` e guarde o **token**.
2. Mande qualquer mensagem para o seu bot.
3. Abra `https://api.telegram.org/bot<TOKEN>/getUpdates` no navegador e copie o número em `"chat":{"id":...}`.

## `secrets.h`

Copie `sketch_remote_alarm/secrets_example.h` para `sketch_remote_alarm/secrets.h` e preencha:

```cpp
#define WIFI_SSID        "sua-rede-2.4GHz"
#define WIFI_SENHA       "sua-senha"
#define TELEGRAM_TOKEN   "123456789:..."
#define TELEGRAM_CHAT_ID "123456789"
#define ALARME_SENHA     "1231"   // 1 a 8 dígitos, só 1, 2 e 3 — troque!
#define ALARME_LOCAL     "Sala"
```

O `secrets.h` está no `.gitignore`: **nunca** suba esse arquivo, o repositório é público.

## Upload

Abra `sketch_remote_alarm/sketch_remote_alarm.ino`, escolha a porta COM e envie (`Ctrl+U`). O Serial (115200) mostra as transições (`[fsm] DISPARAR -> DISPARADO`) e o código HTTP do Telegram.

## Linha de comando (igual ao CI)

```bash
cp sketch_remote_alarm/secrets_example.h sketch_remote_alarm/secrets.h
arduino-cli compile --profile ci sketch_remote_alarm
```

O perfil `ci` do `sketch.yaml` instala o core e as bibliotecas nas versões fixas.
