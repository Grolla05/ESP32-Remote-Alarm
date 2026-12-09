<div align="center">

<img src="docs/prints/esquematico.png" alt="Esquemático da Estação de Alarme com Notificação Remota" width="720">

# Estação de Alarme com Notificação Remota

**Alarme de feixe de luz com ESP32: um laser aponta para um LDR, uma máquina de estados decide quando disparar e o alerta chega no Telegram por HTTPS.**

[![CI](https://github.com/Grolla05/ESP32-Remote-Alarm/actions/workflows/ci.yml/badge.svg)](https://github.com/Grolla05/ESP32-Remote-Alarm/actions/workflows/ci.yml)
![ESP32](https://img.shields.io/badge/placa-ESP32-red)
![Arduino](https://img.shields.io/badge/framework-Arduino%20(C%2B%2B)-teal)
![LTspice](https://img.shields.io/badge/esquem%C3%A1tico-LTspice-blue)
[![Licença MIT](https://img.shields.io/badge/licen%C3%A7a-MIT-green)](LICENSE)

[**🔌 Esquemático**](Esquemático/remote_alarm.asc) · [**📖 Documentação**](docs/README.md) · [**🛠️ Guia de montagem**](docs/02-guia-de-montagem.md)

</div>

---

## 👋 Bem-vindo

A **Estação de Alarme** é a evolução do alarme clássico com LDR: quando alguém corta o feixe do laser, o ESP32 toca a sirene, pisca o LED, mostra tudo na OLED e manda um alerta no Telegram. Em vez de um limiar fixo, o sensor mede a luz ao armar e segue uma **máquina de estados formal** (Desarmado → Armado → Disparado → Silenciado). É o projeto #5 do portfólio **ESP32 Projects** e explora o Wi-Fi com TLS e o FreeRTOS nativos do ESP32.

## 📸 Telas

| Esquemático (LTspice) | OLED — armado |
| :---: | :---: |
| ![Esquemático](docs/prints/esquematico.png) | ![OLED armado, com a barra do LDR e o limiar](docs/prints/oled_armado.png) |
| **OLED — desarmado** | **OLED — contagem de saída** |
| ![OLED desarmado](docs/prints/oled_desarmado.png) | ![OLED na contagem de saída](docs/prints/oled_saida.png) |
| **OLED — disparado** | |
| ![OLED disparado](docs/prints/oled_disparado.png) | |

> Todos os prints estão em [docs/prints/](docs/prints/). As telas da OLED são ilustrativas (`tools/oled_preview.py`). Fotos da montagem real ficam em [circuit_images/](circuit_images/) (pendente).

## ✨ Destaques

- Máquina de estados numa **tabela de transições** (`fsm_alarme.cpp`), com 10 s de saída e sirene que silencia sozinha em 120 s
- Sensor com **linha de base calibrada ao armar**, limiar relativo (−35 %) e confirmação por 5 amostras seguidas
- Base que acompanha devagar a luz ambiente: o entardecer não vira falso alarme
- **Senha por botões** (dígitos 1, 2 e 3), conferida em tempo constante; 3 erros com o alarme armado disparam a sirene
- Alerta no **Telegram por HTTPS** com a CA raiz validada, enviado por uma task do FreeRTOS para a sirene nunca travar
- **54 testes Unity** da lógica no PC e CI que compila o firmware para ESP32 a cada push

## 🚀 Começar

**Montar:** siga o esquemático bloco a bloco no [guia de montagem](docs/02-guia-de-montagem.md).

**Gravar:** copie `sketch_remote_alarm/secrets_example.h` para `secrets.h`, abra `sketch_remote_alarm/sketch_remote_alarm.ino` no Arduino IDE (placa *ESP32 Dev Module*, core 3.x) e envie. Bibliotecas e versões em [docs/05-build-e-ambiente.md](docs/05-build-e-ambiente.md).

**Testar no PC:** `make -C tests` (Linux/CI) ou `mingw32-make -C tests` (Windows/MSYS2).

## 📚 Documentação

Toda a parte técnica está em [**docs/**](docs/README.md): [visão geral](docs/01-visao-geral.md), [guia de montagem](docs/02-guia-de-montagem.md), [hardware e esquemático](docs/03-hardware-e-esquematico.md), [arquitetura do firmware](docs/04-arquitetura.md), [build e ambiente](docs/05-build-e-ambiente.md), [testes](docs/06-testes.md), [solução de problemas](docs/07-solucao-de-problemas.md) e [como contribuir](docs/09-contribuindo.md).

## 👥 Autor

| [<img src="https://github.com/Grolla05.png" width="80"><br>**Felipe Grolla Freitas**](https://github.com/Grolla05) |
| :---: |

<div align="center">

Parte do portfólio **ESP32 Projects** · [Licença MIT](LICENSE)

</div>
