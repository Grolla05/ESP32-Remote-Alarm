# 01 — Visão geral

## Objetivo

Detectar a passagem de alguém por um feixe de luz e avisar de duas formas: **sirene local** e **mensagem no Telegram**. O projeto é uma evolução do alarme com LDR do Arduino: troca o "se escureceu, apita" por uma máquina de estados com delay de saída, calibração, senha e silêncio automático.

## Como funciona, em alto nível

1. Um laser (ou LED forte) aponta para um **LDR**. Com o feixe no sensor, o GPIO34 lê ≈ 2,7 V; com o feixe cortado, ≈ 0,3 V.
2. Você aperta **ARMAR** e tem **10 s** para sair (bipes curtos que aceleram no fim).
3. Ao fim da saída, o ESP32 mede a **linha de base** do LDR por ~0,5 s. Se a luz for fraca demais (feixe desalinhado), ele desiste e avisa.
4. Armado, ele lê o LDR 50 vezes por segundo. Uma queda de 35 % por 5 leituras seguidas é **intrusão**.
5. Na intrusão: sirene, LED rápido, OLED em "DISPARADO" e **alerta no Telegram**.
6. Depois de **120 s** a sirene para (estado **SILENCIADO**), mas o alarme continua ativo: uma nova passagem dispara de novo.
7. A **senha** nos botões 1, 2 e 3 desarma de qualquer estado ativo. Três erros seguidos com o alarme armado contam como sabotagem e disparam.

## Diagrama de estados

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

## O que cada estado mostra

| Estado | LED | Buzzer | OLED | Telegram |
|---|---|---|---|---|
| **DESARMADO** | apagado | mudo | leitura do LDR em mV | — |
| **SAIDA** | pisca 1 Hz | bipe a cada 1 s, acelera nos últimos 3 s | "Armando em Ns" | — |
| **ARMADO** | piscada curta a cada 2 s | mudo | barra do LDR com a marca do limiar | 🛡 alarme armado |
| **DISPARADO** | pisca 5 Hz | sirene intermitente | tempo de sirene e nº do disparo | 🚨 alarme disparado |
| **SILENCIADO** | pisca 1 Hz | mudo | número de disparos | 🔕 sirene silenciada |

Desarmar com senha manda ✅ e uma calibração que falha manda ⚠.

## Fluxo do alerta

```mermaid
flowchart LR
    LDR[LDR no GPIO34] -->|mV a 50 Hz| DET[Detector de feixe]
    DET -->|INTRUSAO| FSM[Máquina de estados]
    BTN[Botões] -->|ARMAR / senha| FSM
    FSM -->|ação| INO[.ino: sirene, LED, OLED]
    FSM -->|ação com mensagem| FILA[Fila FreeRTOS]
    FILA --> TASK[Task Telegram, núcleo 0]
    TASK -->|HTTPS| TG[api.telegram.org]
```
