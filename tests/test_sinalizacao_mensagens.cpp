#include <string.h>
#include "unity.h"
#include "mensagens.h"
#include "sinalizacao.h"

void setUp() {}
void tearDown() {}

static void test_desarmado_tudo_apagado() {
  for (uint32_t t = 0; t < 5000; t += 37) {
    Sinais s = calculaSinais(Estado::DESARMADO, t, 0);
    TEST_ASSERT_FALSE(s.led);
    TEST_ASSERT_FALSE(s.buzzer);
  }
}

static void test_saida_bipa_e_acelera_no_fim() {
  TEST_ASSERT_TRUE(calculaSinais(Estado::SAIDA, 0, 9000).buzzer);
  TEST_ASSERT_FALSE(calculaSinais(Estado::SAIDA, 300, 9000).buzzer);
  TEST_ASSERT_FALSE(calculaSinais(Estado::SAIDA, 250, 9000).buzzer);
  TEST_ASSERT_TRUE(calculaSinais(Estado::SAIDA, 250, 2000).buzzer);  // acelerado
}

static void test_armado_so_pisca_led() {
  int ligado = 0;
  for (uint32_t t = 0; t < 2000; t++) {
    Sinais s = calculaSinais(Estado::ARMADO, t, 0);
    TEST_ASSERT_FALSE(s.buzzer);
    ligado += s.led;
  }
  TEST_ASSERT_EQUAL_INT(80, ligado);
}

static void test_disparado_sirene_intermitente() {
  TEST_ASSERT_TRUE(calculaSinais(Estado::DISPARADO, 100, 0).buzzer);
  TEST_ASSERT_FALSE(calculaSinais(Estado::DISPARADO, 700, 0).buzzer);
  TEST_ASSERT_TRUE(calculaSinais(Estado::DISPARADO, 1100, 0).buzzer);
}

static void test_silenciado_buzzer_mudo() {
  for (uint32_t t = 0; t < 3000; t += 13) TEST_ASSERT_FALSE(calculaSinais(Estado::SILENCIADO, t, 0).buzzer);
  TEST_ASSERT_TRUE(calculaSinais(Estado::SILENCIADO, 100, 0).led);
}

static void test_alerta_disparo() {
  char buf[200];
  TEST_ASSERT_TRUE(formataAlerta(buf, sizeof buf, Acao::DISPARAR, "Sala", 2, 3725));
  TEST_ASSERT_NOT_NULL(strstr(buf, "ALARME DISPARADO"));
  TEST_ASSERT_NOT_NULL(strstr(buf, "Local: Sala"));
  TEST_ASSERT_NOT_NULL(strstr(buf, "Disparos: 2"));
  TEST_ASSERT_NOT_NULL(strstr(buf, "01:02:05"));
}

static void test_acao_sem_alerta_e_buffer_pequeno() {
  char buf[200];
  TEST_ASSERT_FALSE(formataAlerta(buf, sizeof buf, Acao::INICIAR_SAIDA, "Sala", 0, 0));
  TEST_ASSERT_FALSE(formataAlerta(buf, sizeof buf, Acao::NENHUMA, "Sala", 0, 0));
  char pequeno[10];
  TEST_ASSERT_FALSE(formataAlerta(pequeno, sizeof pequeno, Acao::DISPARAR, "Sala", 1, 0));
  TEST_ASSERT_TRUE(formataAlerta(buf, sizeof buf, Acao::SILENCIAR, nullptr, 1, 0));
  TEST_ASSERT_NOT_NULL(strstr(buf, "Local: -"));
}

static void test_duracao_com_dias() {
  char buf[20];
  formataDuracao(90061, buf, sizeof buf);
  TEST_ASSERT_EQUAL_STRING("1d 01:01:01", buf);
  formataDuracao(0, buf, sizeof buf);
  TEST_ASSERT_EQUAL_STRING("00:00:00", buf);
}

static void test_url_encode() {
  char out[64];
  TEST_ASSERT_EQUAL_UINT32(20, urlEncode("a b&c=d\n~.-_", out, sizeof out));
  TEST_ASSERT_EQUAL_STRING("a%20b%26c%3Dd%0A~.-_", out);
  urlEncode("\xC3\xA7", out, sizeof out);  // "ç" em UTF-8
  TEST_ASSERT_EQUAL_STRING("%C3%A7", out);
  urlEncode("", out, sizeof out);
  TEST_ASSERT_EQUAL_STRING("", out);
}

static void test_url_encode_nao_estoura_buffer() {
  char out[6];
  TEST_ASSERT_EQUAL_UINT32(0, urlEncode("a b c", out, sizeof out));  // "a%20b%20c" não cabe
  TEST_ASSERT_EQUAL_UINT32(5, urlEncode("abcde", out, sizeof out));
  TEST_ASSERT_EQUAL_UINT32(0, urlEncode("abcdef", out, sizeof out));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_desarmado_tudo_apagado);
  RUN_TEST(test_saida_bipa_e_acelera_no_fim);
  RUN_TEST(test_armado_so_pisca_led);
  RUN_TEST(test_disparado_sirene_intermitente);
  RUN_TEST(test_silenciado_buzzer_mudo);
  RUN_TEST(test_alerta_disparo);
  RUN_TEST(test_acao_sem_alerta_e_buffer_pequeno);
  RUN_TEST(test_duracao_com_dias);
  RUN_TEST(test_url_encode);
  RUN_TEST(test_url_encode_nao_estoura_buffer);
  return UNITY_END();
}
