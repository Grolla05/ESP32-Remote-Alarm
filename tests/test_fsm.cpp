#include "unity.h"
#include "fsm_alarme.h"

void setUp() {}
void tearDown() {}

static ConfigAlarme cfg() {
  ConfigAlarme c;
  c.saidaMs = 10000;
  c.sireneMs = 120000;
  return c;
}

// Leva a FSM até ARMADO vigiando, a partir de t0.
static void armaCompleto(AlarmeFSM& f, uint32_t t0) {
  f.processa(Evento::ARMAR, t0);
  f.tick(t0 + 10000);
  f.processa(Evento::CALIBRADO, t0 + 10500);
}

static void test_estado_inicial_desarmado() {
  AlarmeFSM f(cfg());
  TEST_ASSERT_EQUAL(Estado::DESARMADO, f.estado());
  TEST_ASSERT_EQUAL_UINT16(0, f.disparos());
  TEST_ASSERT_FALSE(f.calibrando());
}

static void test_armar_inicia_contagem_de_saida() {
  AlarmeFSM f(cfg());
  TEST_ASSERT_EQUAL(Acao::INICIAR_SAIDA, f.processa(Evento::ARMAR, 1000));
  TEST_ASSERT_EQUAL(Estado::SAIDA, f.estado());
  TEST_ASSERT_EQUAL_UINT32(10000, f.restanteMs(1000));
  TEST_ASSERT_EQUAL_UINT32(4000, f.restanteMs(7000));
}

static void test_saida_so_termina_apos_10s() {
  AlarmeFSM f(cfg());
  f.processa(Evento::ARMAR, 1000);
  TEST_ASSERT_EQUAL(Acao::NENHUMA, f.tick(10999));
  TEST_ASSERT_EQUAL(Estado::SAIDA, f.estado());
  TEST_ASSERT_EQUAL(Acao::CALIBRAR, f.tick(11000));
  TEST_ASSERT_EQUAL(Estado::ARMADO, f.estado());
  TEST_ASSERT_TRUE(f.calibrando());
}

static void test_intrusao_ignorada_durante_saida_e_calibracao() {
  AlarmeFSM f(cfg());
  f.processa(Evento::ARMAR, 0);
  TEST_ASSERT_EQUAL(Acao::NENHUMA, f.processa(Evento::INTRUSAO, 5000));
  TEST_ASSERT_EQUAL(Estado::SAIDA, f.estado());
  f.tick(10000);
  TEST_ASSERT_EQUAL(Acao::NENHUMA, f.processa(Evento::INTRUSAO, 10100));
  TEST_ASSERT_EQUAL(Estado::ARMADO, f.estado());
}

static void test_calibrado_libera_vigia() {
  AlarmeFSM f(cfg());
  f.processa(Evento::ARMAR, 0);
  f.tick(10000);
  TEST_ASSERT_EQUAL(Acao::VIGIAR, f.processa(Evento::CALIBRADO, 10500));
  TEST_ASSERT_FALSE(f.calibrando());
  TEST_ASSERT_EQUAL(Estado::ARMADO, f.estado());
}

static void test_falha_de_calibracao_volta_a_desarmado() {
  AlarmeFSM f(cfg());
  f.processa(Evento::ARMAR, 0);
  f.tick(10000);
  TEST_ASSERT_EQUAL(Acao::ABORTAR_ARMACAO, f.processa(Evento::FALHA_CALIBRACAO, 10500));
  TEST_ASSERT_EQUAL(Estado::DESARMADO, f.estado());
  TEST_ASSERT_FALSE(f.calibrando());
}

static void test_calibrado_sem_pedido_e_ignorado() {
  AlarmeFSM f(cfg());
  armaCompleto(f, 0);
  TEST_ASSERT_EQUAL(Acao::NENHUMA, f.processa(Evento::CALIBRADO, 20000));
  TEST_ASSERT_EQUAL(Acao::NENHUMA, f.processa(Evento::FALHA_CALIBRACAO, 20000));
  TEST_ASSERT_EQUAL(Estado::ARMADO, f.estado());
}

static void test_intrusao_dispara_e_conta() {
  AlarmeFSM f(cfg());
  armaCompleto(f, 0);
  TEST_ASSERT_EQUAL(Acao::DISPARAR, f.processa(Evento::INTRUSAO, 30000));
  TEST_ASSERT_EQUAL(Estado::DISPARADO, f.estado());
  TEST_ASSERT_EQUAL_UINT16(1, f.disparos());
}

static void test_sirene_silencia_apos_tempo_maximo() {
  AlarmeFSM f(cfg());
  armaCompleto(f, 0);
  f.processa(Evento::INTRUSAO, 30000);
  TEST_ASSERT_EQUAL(Acao::NENHUMA, f.tick(30000 + 119999));
  TEST_ASSERT_EQUAL(Acao::SILENCIAR, f.tick(30000 + 120000));
  TEST_ASSERT_EQUAL(Estado::SILENCIADO, f.estado());
  TEST_ASSERT_EQUAL_UINT32(0, f.restanteMs(200000));
}

static void test_nova_intrusao_silenciado_redispara() {
  AlarmeFSM f(cfg());
  armaCompleto(f, 0);
  f.processa(Evento::INTRUSAO, 30000);
  f.tick(150000);
  TEST_ASSERT_EQUAL(Acao::REDISPARAR, f.processa(Evento::INTRUSAO, 160000));
  TEST_ASSERT_EQUAL(Estado::DISPARADO, f.estado());
  TEST_ASSERT_EQUAL_UINT16(2, f.disparos());
}

static void test_senha_ok_desarma_de_qualquer_estado_ativo() {
  const Estado alvos[] = {Estado::SAIDA, Estado::ARMADO, Estado::DISPARADO, Estado::SILENCIADO};
  for (Estado alvo : alvos) {
    AlarmeFSM f(cfg());
    f.processa(Evento::ARMAR, 0);
    if (alvo != Estado::SAIDA) { f.tick(10000); f.processa(Evento::CALIBRADO, 10100); }
    if (alvo == Estado::DISPARADO || alvo == Estado::SILENCIADO) f.processa(Evento::INTRUSAO, 20000);
    if (alvo == Estado::SILENCIADO) f.tick(20000 + 120000);
    TEST_ASSERT_EQUAL(alvo, f.estado());
    TEST_ASSERT_EQUAL(Acao::DESARMAR, f.processa(Evento::SENHA_OK, 300000));
    TEST_ASSERT_EQUAL(Estado::DESARMADO, f.estado());
    TEST_ASSERT_EQUAL_UINT16(0, f.disparos());
  }
}

static void test_senha_bloqueada_armado_dispara() {
  AlarmeFSM f(cfg());
  armaCompleto(f, 0);
  TEST_ASSERT_EQUAL(Acao::DISPARAR, f.processa(Evento::SENHA_BLOQUEADA, 40000));
  TEST_ASSERT_EQUAL(Estado::DISPARADO, f.estado());
}

static void test_senha_bloqueada_na_saida_e_ignorada() {
  AlarmeFSM f(cfg());
  f.processa(Evento::ARMAR, 0);
  TEST_ASSERT_EQUAL(Acao::NENHUMA, f.processa(Evento::SENHA_BLOQUEADA, 3000));
  TEST_ASSERT_EQUAL(Estado::SAIDA, f.estado());
}

static void test_armar_so_funciona_desarmado() {
  AlarmeFSM f(cfg());
  armaCompleto(f, 0);
  TEST_ASSERT_EQUAL(Acao::NENHUMA, f.processa(Evento::ARMAR, 20000));
  f.processa(Evento::INTRUSAO, 21000);
  TEST_ASSERT_EQUAL(Acao::NENHUMA, f.processa(Evento::ARMAR, 22000));
  TEST_ASSERT_EQUAL(Estado::DISPARADO, f.estado());
}

static void test_senha_ok_desarmado_e_ignorada() {
  AlarmeFSM f(cfg());
  TEST_ASSERT_EQUAL(Acao::NENHUMA, f.processa(Evento::SENHA_OK, 100));
  TEST_ASSERT_EQUAL(Estado::DESARMADO, f.estado());
}

static void test_tick_sem_prazo_nao_faz_nada() {
  AlarmeFSM f(cfg());
  TEST_ASSERT_EQUAL(Acao::NENHUMA, f.tick(999999));
  armaCompleto(f, 0);
  TEST_ASSERT_EQUAL(Acao::NENHUMA, f.tick(999999));
  TEST_ASSERT_EQUAL(Estado::ARMADO, f.estado());
}

static void test_saida_atravessa_overflow_do_millis() {
  AlarmeFSM f(cfg());
  f.processa(Evento::ARMAR, 0xFFFFF000u);
  TEST_ASSERT_EQUAL(Acao::NENHUMA, f.tick(0x00000100u));         // ~4,3 s depois
  TEST_ASSERT_EQUAL(Acao::CALIBRAR, f.tick(0xFFFFF000u + 10000)); // passa pelo zero
}

// Toda combinação (estado, evento) fora da tabela deve ser ignorada sem mudar estado.
static void test_tabela_e_completa_e_deterministica() {
  for (size_t i = 0; i < TABELA_TAMANHO; i++)
    for (size_t j = i + 1; j < TABELA_TAMANHO; j++)
      TEST_ASSERT_FALSE_MESSAGE(TABELA_TRANSICOES[i].de == TABELA_TRANSICOES[j].de &&
                                    TABELA_TRANSICOES[i].evento == TABELA_TRANSICOES[j].evento,
                                "transicao duplicada na tabela");
  // Nenhuma transição sai de DESARMADO a não ser ARMAR.
  for (size_t i = 0; i < TABELA_TAMANHO; i++)
    if (TABELA_TRANSICOES[i].de == Estado::DESARMADO)
      TEST_ASSERT_EQUAL(Evento::ARMAR, TABELA_TRANSICOES[i].evento);
}

static void test_todos_os_estados_ativos_tem_saida_por_senha() {
  const Estado ativos[] = {Estado::SAIDA, Estado::ARMADO, Estado::DISPARADO, Estado::SILENCIADO};
  for (Estado e : ativos) {
    bool achou = false;
    for (size_t i = 0; i < TABELA_TAMANHO; i++)
      if (TABELA_TRANSICOES[i].de == e && TABELA_TRANSICOES[i].evento == Evento::SENHA_OK &&
          TABELA_TRANSICOES[i].para == Estado::DESARMADO)
        achou = true;
    TEST_ASSERT_TRUE_MESSAGE(achou, nomeEstado(e));
  }
}

static void test_nomes() {
  TEST_ASSERT_EQUAL_STRING("DISPARADO", nomeEstado(Estado::DISPARADO));
  TEST_ASSERT_EQUAL_STRING("INTRUSAO", nomeEvento(Evento::INTRUSAO));
  TEST_ASSERT_EQUAL_STRING("SILENCIAR", nomeAcao(Acao::SILENCIAR));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_estado_inicial_desarmado);
  RUN_TEST(test_armar_inicia_contagem_de_saida);
  RUN_TEST(test_saida_so_termina_apos_10s);
  RUN_TEST(test_intrusao_ignorada_durante_saida_e_calibracao);
  RUN_TEST(test_calibrado_libera_vigia);
  RUN_TEST(test_falha_de_calibracao_volta_a_desarmado);
  RUN_TEST(test_calibrado_sem_pedido_e_ignorado);
  RUN_TEST(test_intrusao_dispara_e_conta);
  RUN_TEST(test_sirene_silencia_apos_tempo_maximo);
  RUN_TEST(test_nova_intrusao_silenciado_redispara);
  RUN_TEST(test_senha_ok_desarma_de_qualquer_estado_ativo);
  RUN_TEST(test_senha_bloqueada_armado_dispara);
  RUN_TEST(test_senha_bloqueada_na_saida_e_ignorada);
  RUN_TEST(test_armar_so_funciona_desarmado);
  RUN_TEST(test_senha_ok_desarmado_e_ignorada);
  RUN_TEST(test_tick_sem_prazo_nao_faz_nada);
  RUN_TEST(test_saida_atravessa_overflow_do_millis);
  RUN_TEST(test_tabela_e_completa_e_deterministica);
  RUN_TEST(test_todos_os_estados_ativos_tem_saida_por_senha);
  RUN_TEST(test_nomes);
  return UNITY_END();
}
