#include "unity.h"
#include "detector_feixe.h"

void setUp() {}
void tearDown() {}

typedef DetectorFeixe::Saida S;

static ConfigDetector cfg() {
  ConfigDetector c;
  c.amostrasCalibracao = 10;
  c.quedaRelativa = 0.35f;
  c.confirmacoes = 5;
  c.restauracoes = 4;
  c.baseMinimaMv = 400;
  c.alphaDeriva = 0.01f;
  return c;
}

static void calibra(DetectorFeixe& d, uint16_t mv) {
  d.iniciaCalibracao();
  for (int i = 0; i < 9; i++) TEST_ASSERT_EQUAL(S::NENHUMA, d.amostra(mv));
  TEST_ASSERT_EQUAL(S::CALIBRADO, d.amostra(mv));
}

static void test_inativo_ignora_leituras() {
  DetectorFeixe d(cfg());
  TEST_ASSERT_EQUAL(DetectorFeixe::Fase::INATIVO, d.fase());
  TEST_ASSERT_EQUAL(S::NENHUMA, d.amostra(0));
  TEST_ASSERT_EQUAL_UINT16(0, d.limiarMv());
}

static void test_calibracao_faz_media_e_calcula_limiar() {
  DetectorFeixe d(cfg());
  d.iniciaCalibracao();
  for (int i = 0; i < 5; i++) d.amostra(1900);
  for (int i = 0; i < 4; i++) d.amostra(2100);
  TEST_ASSERT_EQUAL(S::CALIBRADO, d.amostra(2100));
  TEST_ASSERT_FLOAT_WITHIN(0.5f, 2000.0f, d.base());
  TEST_ASSERT_UINT16_WITHIN(1, 1300, d.limiarMv());  // 2000 * 0,65
  TEST_ASSERT_EQUAL(DetectorFeixe::Fase::VIGIANDO, d.fase());
}

static void test_feixe_ausente_falha_calibracao() {
  DetectorFeixe d(cfg());
  d.iniciaCalibracao();
  for (int i = 0; i < 9; i++) d.amostra(150);
  TEST_ASSERT_EQUAL(S::FALHA_CALIBRACAO, d.amostra(150));
  TEST_ASSERT_EQUAL(DetectorFeixe::Fase::INATIVO, d.fase());
}

static void test_intrusao_exige_n_amostras_consecutivas() {
  DetectorFeixe d(cfg());
  calibra(d, 2000);
  for (int i = 0; i < 4; i++) TEST_ASSERT_EQUAL(S::NENHUMA, d.amostra(500));
  TEST_ASSERT_EQUAL_UINT8(4, d.consecutivas());
  TEST_ASSERT_EQUAL(S::INTRUSAO, d.amostra(500));
  TEST_ASSERT_TRUE(d.interrompido());
}

static void test_queda_curta_nao_dispara() {
  DetectorFeixe d(cfg());
  calibra(d, 2000);
  for (int ciclo = 0; ciclo < 20; ciclo++) {
    for (int i = 0; i < 4; i++) TEST_ASSERT_EQUAL(S::NENHUMA, d.amostra(300));  // inseto, piscada
    TEST_ASSERT_EQUAL(S::NENHUMA, d.amostra(2000));
  }
  TEST_ASSERT_FALSE(d.interrompido());
}

static void test_queda_pequena_nao_e_intrusao() {
  DetectorFeixe d(cfg());
  calibra(d, 2000);
  for (int i = 0; i < 100; i++) TEST_ASSERT_EQUAL(S::NENHUMA, d.amostra(1400));  // -30%, acima do limiar
}

static void test_base_segue_variacao_lenta_do_ambiente() {
  DetectorFeixe d(cfg());
  calibra(d, 2000);
  // Entardecer: luz cai 1 mV por amostra até 1100 mV (-45%, abaixo do limiar inicial).
  for (int mv = 2000; mv >= 1100; mv--) TEST_ASSERT_EQUAL(S::NENHUMA, d.amostra((uint16_t)mv));
  TEST_ASSERT_LESS_THAN_FLOAT(1300.0f, d.base());
  // Mas um corte de feixe ainda é detectado com a base nova.
  for (int i = 0; i < 4; i++) d.amostra(200);
  TEST_ASSERT_EQUAL(S::INTRUSAO, d.amostra(200));
}

static void test_base_nao_segue_durante_corte() {
  DetectorFeixe d(cfg());
  calibra(d, 2000);
  for (int i = 0; i < 50; i++) d.amostra(300);
  TEST_ASSERT_FLOAT_WITHIN(0.5f, 2000.0f, d.base());
}

static void test_uma_intrusao_por_interrupcao_e_restauracao() {
  DetectorFeixe d(cfg());
  calibra(d, 2000);
  for (int i = 0; i < 5; i++) d.amostra(300);
  for (int i = 0; i < 50; i++) TEST_ASSERT_EQUAL(S::NENHUMA, d.amostra(300));  // continua cortado
  for (int i = 0; i < 3; i++) TEST_ASSERT_EQUAL(S::NENHUMA, d.amostra(2000));
  TEST_ASSERT_EQUAL(S::RESTAURADO, d.amostra(2000));
  TEST_ASSERT_FALSE(d.interrompido());
  for (int i = 0; i < 4; i++) d.amostra(300);
  TEST_ASSERT_EQUAL(S::INTRUSAO, d.amostra(300));  // nova passagem gera novo evento
}

static void test_restauracao_exige_amostras_seguidas() {
  DetectorFeixe d(cfg());
  calibra(d, 2000);
  for (int i = 0; i < 5; i++) d.amostra(300);
  for (int i = 0; i < 10; i++) {
    d.amostra(2000); d.amostra(2000); d.amostra(2000);
    TEST_ASSERT_EQUAL(S::NENHUMA, d.amostra(300));  // pisca: não restaura
  }
  TEST_ASSERT_TRUE(d.interrompido());
}

static void test_recalibrar_zera_estado() {
  DetectorFeixe d(cfg());
  calibra(d, 2000);
  for (int i = 0; i < 5; i++) d.amostra(300);
  calibra(d, 1000);
  TEST_ASSERT_FALSE(d.interrompido());
  TEST_ASSERT_FLOAT_WITHIN(0.5f, 1000.0f, d.base());
  d.para();
  TEST_ASSERT_EQUAL(DetectorFeixe::Fase::INATIVO, d.fase());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_inativo_ignora_leituras);
  RUN_TEST(test_calibracao_faz_media_e_calcula_limiar);
  RUN_TEST(test_feixe_ausente_falha_calibracao);
  RUN_TEST(test_intrusao_exige_n_amostras_consecutivas);
  RUN_TEST(test_queda_curta_nao_dispara);
  RUN_TEST(test_queda_pequena_nao_e_intrusao);
  RUN_TEST(test_base_segue_variacao_lenta_do_ambiente);
  RUN_TEST(test_base_nao_segue_durante_corte);
  RUN_TEST(test_uma_intrusao_por_interrupcao_e_restauracao);
  RUN_TEST(test_restauracao_exige_amostras_seguidas);
  RUN_TEST(test_recalibrar_zera_estado);
  return UNITY_END();
}
