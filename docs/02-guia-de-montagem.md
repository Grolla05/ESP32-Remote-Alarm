# 02 — Guia de montagem

Monte com o ESP32 **desligado do USB**. Siga o esquemático [`Esquemático/remote_alarm.asc`](../Esquemático/remote_alarm.asc) (render em [prints/esquematico.png](prints/esquematico.png)): rótulos iguais são o mesmo fio e o triângulo é o GND comum.

## Peças

| Qtd | Componente | Especificação |
|:---:|---|---|
| 1 | ESP32 DevKit | ESP32-WROOM-32, Wi-Fi 2,4 GHz |
| 1 | OLED SSD1306 | 128×64, I2C, endereço `0x3C` |
| 1 | LDR | GL5528 (ou similar) |
| 1 | Emissor do feixe | Módulo laser KY-008 (5 V) ou LED de alto brilho + 100 Ω |
| 1 | Resistor 10 kΩ | Divisor com o LDR |
| 1 | Capacitor 100 nF | Filtro no GPIO34 |
| 1 | Transistor 2N2222 | Chave do buzzer |
| 1 | Buzzer **ativo** 5 V | Sirene |
| 1 | Diodo 1N4148 | Proteção do transistor |
| 1 | Resistor 1 kΩ | Base do transistor |
| 1 | LED vermelho + resistor 220 Ω | Estado |
| 4 | Push buttons | ARMAR, 1, 2, 3 |
| — | Protoboard, jumpers, cabo USB | — |

## Passo a passo

1. **Trilhos:** ligue o **GND** do ESP32 no trilho azul, o **3V3** num trilho vermelho e o **VIN (5 V)** em outro trilho, bem identificado.
2. **OLED:** VCC no 3V3, GND no GND, SDA no **GPIO21**, SCL no **GPIO22**.
3. **LDR:** uma perna no 3V3, a outra no **GPIO34**. Do GPIO34 ao GND: resistor de **10 kΩ** e capacitor de **100 nF**, lado a lado.
4. **Laser:** KY-008 com `S`/`+` no 5 V e `-` no GND (ou LED + 100 Ω no 5 V). Aponte para o LDR; ajuste depois com a OLED.
5. **Botões:** cada botão com um lado no GND e o outro em: ARMAR → **GPIO4**, 1 → **GPIO32**, 2 → **GPIO33**, 3 → **GPIO25**. Não precisa resistor (pull-up interno).
6. **Transistor:** 2N2222 com o **emissor no GND**. **GPIO26** → resistor 1 kΩ → **base**.
7. **Buzzer:** (+) no 5 V, (−) no **coletor** do 2N2222.
8. **Diodo:** 1N4148 entre coletor e 5 V, com a **faixa (catodo) no 5 V**.
9. **LED:** **GPIO27** → 220 Ω → perna longa do LED; perna curta no GND.
10. Ligue o USB e grave o firmware ([05 — Build e ambiente](05-build-e-ambiente.md)).

## Tabela de ligações

| ESP32 | Liga em |
|---|---|
| GPIO34 | Nó LDR / 10 kΩ / 100 nF |
| GPIO4 | Botão ARMAR (outro lado no GND) |
| GPIO32 / GPIO33 / GPIO25 | Botões 1 / 2 / 3 (outro lado no GND) |
| GPIO26 | 1 kΩ → base do 2N2222 |
| GPIO27 | 220 Ω → LED vermelho |
| GPIO21 / GPIO22 | SDA / SCL da OLED |
| 3V3 | VCC da OLED, topo do LDR |
| VIN (5 V) | Buzzer (+), laser, catodo do 1N4148 |
| GND | Tudo que vai ao GND |

## Checklist antes de ligar

- [ ] Nada do 5 V encostando em pino de GPIO (o ESP32 é 3,3 V)
- [ ] LDR no **GPIO34** (ADC1), não em pino de ADC2
- [ ] Diodo com a faixa virada para o 5 V
- [ ] Emissor do 2N2222 no GND (veja a pinagem do seu transistor: E-B-C na face plana)
- [ ] Buzzer **ativo** (o passivo só faz um clique com nível fixo)
- [ ] `secrets.h` criado e preenchido

## Alinhando o feixe

Desarmado, a OLED mostra o LDR em mV. Com o laser no sensor o valor deve ficar acima de 400 mV, de preferência acima de 1500 mV. Cortando o feixe com a mão, deve cair perto de zero. Um tubinho preto na frente do LDR reduz a influência da luz ambiente.
