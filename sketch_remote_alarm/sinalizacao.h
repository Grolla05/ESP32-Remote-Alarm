#pragma once
// Padrões de LED e buzzer por estado, C++ puro: o .ino só escreve o resultado nos pinos.
#include <stdint.h>
#include "fsm_alarme.h"

struct Sinais {
  bool led;
  bool buzzer;
};

// msNoEstado: tempo desde que entrou no estado; restanteMs: prazo restante (saída).
Sinais calculaSinais(Estado e, uint32_t msNoEstado, uint32_t restanteMs);
