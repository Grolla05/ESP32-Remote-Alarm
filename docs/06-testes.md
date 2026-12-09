# 06 — Testes

A lógica roda no PC, sem placa, com o framework **Unity** (vendorizado em `tests/vendor/unity/`).

## Como rodar

```bash
make -C tests            # Linux / macOS / CI
mingw32-make -C tests    # Windows (MSYS2 UCRT64)
```

O `Makefile` compila cada `tests/test_*.cpp` com todos os `.cpp` do sketch usando `-std=c++17 -Wall -Wextra -Werror` e roda um por um. Qualquer falha interrompe.

## O que é testado (54 testes)

| Arquivo | Testes | O que cobre |
|---|:---:|---|
| `test_fsm.cpp` | 20 | Cada transição da tabela, delay de saída exato (10 s), intrusão ignorada na saída e na calibração, falha de calibração, sirene silenciando em 120 s, redisparo, senha desarmando de todos os estados ativos, bloqueio por senha, overflow do `millis()`, tabela sem transições duplicadas |
| `test_detector.cpp` | 11 | Média da calibração e limiar relativo, feixe ausente, confirmação por N amostras, quedas curtas e pequenas ignoradas, base seguindo o entardecer, um evento por interrupção, restauração com histerese |
| `test_senha.cpp` | 8 | Código válido/inválido, acerto, erro, bloqueio após 3 erros, dígito inválido, timeout da entrada parcial |
| `test_sinalizacao_mensagens.cpp` | 10 | Padrões de LED/buzzer por estado, texto dos alertas, duração formatada, `urlEncode` (UTF-8 e buffer pequeno) |
| `test_debounce.cpp` | 5 | Debounce dos botões, inclusive no overflow do `millis()` |

Fica fora (teste manual na placa): Wi-Fi, HTTPS, OLED, ADC real e o som do buzzer.

## CI

`.github/workflows/ci.yml` roda em todo push e pull request:

1. **Testes unitários (host):** `make -C tests`.
2. **Compilar firmware (ESP32):** copia o `secrets_example.h` e roda `arduino-cli compile --profile ci`.

## Como adicionar um teste

1. Crie `tests/test_<assunto>.cpp` com `setUp()`, `tearDown()`, funções `static void test_...()` e um `main()` com `UNITY_BEGIN()`, `RUN_TEST(...)` e `UNITY_END()`.
2. Inclua só headers do sketch que não dependem de `Arduino.h`.
3. Rode `mingw32-make -C tests`. O `Makefile` encontra o arquivo novo sozinho.
