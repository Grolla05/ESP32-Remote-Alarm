#include "sinalizacao.h"

// true durante os primeiros `ligadoMs` de cada período.
static bool pulso(uint32_t t, uint32_t periodoMs, uint32_t ligadoMs) { return (t % periodoMs) < ligadoMs; }

Sinais calculaSinais(Estado e, uint32_t t, uint32_t restanteMs) {
  switch (e) {
    case Estado::DESARMADO:
      return {false, false};
    case Estado::SAIDA:
      // Bipe a cada 1 s; nos últimos 3 s acelera (4 por segundo) avisando que vai armar.
      if (restanteMs <= 3000) return {pulso(t, 250, 125), pulso(t, 250, 60)};
      return {pulso(t, 1000, 500), pulso(t, 1000, 60)};
    case Estado::ARMADO:
      return {pulso(t, 2000, 80), false};  // piscada curta: "estou vigiando"
    case Estado::DISPARADO:
      return {pulso(t, 200, 100), pulso(t, 1000, 600)};  // sirene intermitente
    case Estado::SILENCIADO:
      return {pulso(t, 1000, 250), false};  // LED lembra que houve disparo
  }
  return {false, false};
}
