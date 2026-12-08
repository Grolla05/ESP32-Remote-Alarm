#pragma once
// Máquina de estados do alarme em C++ puro (sem Arduino.h): testável no host.
//
//   DESARMADO --ARMAR--> SAIDA --(10 s)--> ARMADO --INTRUSAO--> DISPARADO --(tempo)--> SILENCIADO
//
// Cada transição está numa tabela (TABELA_TRANSICOES): estado de origem + evento
// -> estado de destino + ação que o firmware executa (calibrar, ligar sirene, avisar
// no Telegram...). Evento que não está na tabela para o estado atual é ignorado.
// O tempo entra como parâmetro (millis() no firmware, valor fixo nos testes).
#include <stddef.h>
#include <stdint.h>

enum class Estado : uint8_t {
  DESARMADO,   // sistema parado, sem vigiar o feixe
  SAIDA,       // contagem de saída: dá tempo de sair antes de vigiar
  ARMADO,      // vigiando o feixe
  DISPARADO,   // sirene ligada, alerta enviado
  SILENCIADO,  // sirene desligada por tempo, mas ainda em alarme (exige senha)
};

enum class Evento : uint8_t {
  ARMAR,             // botão ARMAR
  SENHA_OK,          // senha correta digitada
  SENHA_BLOQUEADA,   // tentativas de senha esgotadas (sabotagem)
  FIM_SAIDA,         // contagem de saída terminou (gerado por tick)
  CALIBRADO,         // detector terminou de medir a linha de base
  FALHA_CALIBRACAO,  // feixe ausente/fraco ao armar
  INTRUSAO,          // detector confirmou feixe interrompido
  FIM_SIRENE,        // sirene tocou o tempo máximo (gerado por tick)
};

enum class Acao : uint8_t {
  NENHUMA,            // evento ignorado (não há transição)
  INICIAR_SAIDA,      // começa a contagem de saída (bipes curtos)
  CALIBRAR,           // fim da saída: detector mede a linha de base
  VIGIAR,             // calibração ok: alarme ativo
  ABORTAR_ARMACAO,    // calibração falhou: volta a desarmado e avisa
  DISPARAR,           // liga sirene + alerta Telegram
  SILENCIAR,          // desliga sirene, mantém alarme
  REDISPARAR,         // nova intrusão com alarme silenciado
  DESARMAR,           // senha correta: desliga tudo
};

struct Transicao {
  Estado de;
  Evento evento;
  Estado para;
  Acao acao;
};

extern const Transicao TABELA_TRANSICOES[];
extern const size_t TABELA_TAMANHO;

struct ConfigAlarme {
  uint32_t saidaMs  = 10000;   // delay de saída
  uint32_t sireneMs = 120000;  // tempo máximo de sirene antes de silenciar
};

class AlarmeFSM {
 public:
  explicit AlarmeFSM(const ConfigAlarme& cfg = ConfigAlarme());

  // Aplica um evento. Retorna a ação da transição, ou NENHUMA se ignorado.
  Acao processa(Evento ev, uint32_t agora);

  // Gera os eventos de tempo (FIM_SAIDA, FIM_SIRENE). Chamar a cada volta do loop.
  Acao tick(uint32_t agora);

  Estado estado() const { return estado_; }
  uint32_t entrouEm() const { return entrouEm_; }
  uint32_t msNoEstado(uint32_t agora) const { return agora - entrouEm_; }
  // Tempo que falta para o próximo evento de tempo (0 se o estado não tem prazo).
  uint32_t restanteMs(uint32_t agora) const;
  // Quantas vezes disparou desde o último DESARMAR.
  uint16_t disparos() const { return disparos_; }
  // true entre o fim da saída e o CALIBRADO: armado, mas ainda medindo a linha de base.
  bool calibrando() const { return calibrando_; }

 private:
  ConfigAlarme cfg_;
  Estado   estado_;
  uint32_t entrouEm_;
  uint16_t disparos_;
  bool     calibrando_;
};

const char* nomeEstado(Estado e);
const char* nomeEvento(Evento e);
const char* nomeAcao(Acao a);
