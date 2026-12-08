#include "fsm_alarme.h"

// Tabela de transições: a "fonte da verdade" da máquina de estados.
// O diagrama Mermaid do README é desenhado a partir dela.
const Transicao TABELA_TRANSICOES[] = {
    {Estado::DESARMADO,  Evento::ARMAR,            Estado::SAIDA,      Acao::INICIAR_SAIDA},
    {Estado::SAIDA,      Evento::SENHA_OK,         Estado::DESARMADO,  Acao::DESARMAR},
    {Estado::SAIDA,      Evento::FIM_SAIDA,        Estado::ARMADO,     Acao::CALIBRAR},
    {Estado::ARMADO,     Evento::CALIBRADO,        Estado::ARMADO,     Acao::VIGIAR},
    {Estado::ARMADO,     Evento::FALHA_CALIBRACAO, Estado::DESARMADO,  Acao::ABORTAR_ARMACAO},
    {Estado::ARMADO,     Evento::INTRUSAO,         Estado::DISPARADO,  Acao::DISPARAR},
    {Estado::ARMADO,     Evento::SENHA_BLOQUEADA,  Estado::DISPARADO,  Acao::DISPARAR},
    {Estado::ARMADO,     Evento::SENHA_OK,         Estado::DESARMADO,  Acao::DESARMAR},
    {Estado::DISPARADO,  Evento::SENHA_OK,         Estado::DESARMADO,  Acao::DESARMAR},
    {Estado::DISPARADO,  Evento::FIM_SIRENE,       Estado::SILENCIADO, Acao::SILENCIAR},
    {Estado::SILENCIADO, Evento::INTRUSAO,         Estado::DISPARADO,  Acao::REDISPARAR},
    {Estado::SILENCIADO, Evento::SENHA_BLOQUEADA,  Estado::DISPARADO,  Acao::REDISPARAR},
    {Estado::SILENCIADO, Evento::SENHA_OK,         Estado::DESARMADO,  Acao::DESARMAR},
};
const size_t TABELA_TAMANHO = sizeof(TABELA_TRANSICOES) / sizeof(TABELA_TRANSICOES[0]);

AlarmeFSM::AlarmeFSM(const ConfigAlarme& cfg)
    : cfg_(cfg), estado_(Estado::DESARMADO), entrouEm_(0), disparos_(0), calibrando_(false) {}

Acao AlarmeFSM::processa(Evento ev, uint32_t agora) {
  // Enquanto mede a linha de base, o feixe ainda não é confiável.
  if (calibrando_ && ev == Evento::INTRUSAO) return Acao::NENHUMA;
  // Resultado de calibração só faz sentido se uma calibração foi pedida.
  if (!calibrando_ && (ev == Evento::CALIBRADO || ev == Evento::FALHA_CALIBRACAO)) return Acao::NENHUMA;

  for (size_t i = 0; i < TABELA_TAMANHO; i++) {
    const Transicao& t = TABELA_TRANSICOES[i];
    if (t.de != estado_ || t.evento != ev) continue;
    estado_   = t.para;
    entrouEm_ = agora;
    switch (t.acao) {
      case Acao::CALIBRAR:        calibrando_ = true; break;
      case Acao::VIGIAR:          calibrando_ = false; break;
      case Acao::ABORTAR_ARMACAO: calibrando_ = false; break;
      case Acao::DISPARAR:
      case Acao::REDISPARAR:      calibrando_ = false; disparos_++; break;
      case Acao::DESARMAR:        calibrando_ = false; disparos_ = 0; break;
      default: break;
    }
    return t.acao;
  }
  return Acao::NENHUMA;
}

Acao AlarmeFSM::tick(uint32_t agora) {
  const uint32_t passou = agora - entrouEm_;  // aritmética sem sinal: segura no overflow do millis()
  if (estado_ == Estado::SAIDA && passou >= cfg_.saidaMs) return processa(Evento::FIM_SAIDA, agora);
  if (estado_ == Estado::DISPARADO && passou >= cfg_.sireneMs) return processa(Evento::FIM_SIRENE, agora);
  return Acao::NENHUMA;
}

uint32_t AlarmeFSM::restanteMs(uint32_t agora) const {
  uint32_t prazo;
  if (estado_ == Estado::SAIDA) prazo = cfg_.saidaMs;
  else if (estado_ == Estado::DISPARADO) prazo = cfg_.sireneMs;
  else return 0;
  const uint32_t passou = agora - entrouEm_;
  return passou >= prazo ? 0 : prazo - passou;
}

const char* nomeEstado(Estado e) {
  switch (e) {
    case Estado::DESARMADO:  return "DESARMADO";
    case Estado::SAIDA:      return "SAIDA";
    case Estado::ARMADO:     return "ARMADO";
    case Estado::DISPARADO:  return "DISPARADO";
    case Estado::SILENCIADO: return "SILENCIADO";
  }
  return "?";
}

const char* nomeEvento(Evento e) {
  switch (e) {
    case Evento::ARMAR:            return "ARMAR";
    case Evento::SENHA_OK:         return "SENHA_OK";
    case Evento::SENHA_BLOQUEADA:  return "SENHA_BLOQUEADA";
    case Evento::FIM_SAIDA:        return "FIM_SAIDA";
    case Evento::CALIBRADO:        return "CALIBRADO";
    case Evento::FALHA_CALIBRACAO: return "FALHA_CALIBRACAO";
    case Evento::INTRUSAO:         return "INTRUSAO";
    case Evento::FIM_SIRENE:       return "FIM_SIRENE";
  }
  return "?";
}

const char* nomeAcao(Acao a) {
  switch (a) {
    case Acao::NENHUMA:         return "NENHUMA";
    case Acao::INICIAR_SAIDA:   return "INICIAR_SAIDA";
    case Acao::CALIBRAR:        return "CALIBRAR";
    case Acao::VIGIAR:          return "VIGIAR";
    case Acao::ABORTAR_ARMACAO: return "ABORTAR_ARMACAO";
    case Acao::DISPARAR:        return "DISPARAR";
    case Acao::SILENCIAR:       return "SILENCIAR";
    case Acao::REDISPARAR:      return "REDISPARAR";
    case Acao::DESARMAR:        return "DESARMAR";
  }
  return "?";
}
