#include "unity.h"
#include "senha.h"

void setUp() {}
void tearDown() {}

typedef Senha::Resultado R;

static R digita(Senha& s, const char* seq, uint32_t t0) {
  R r = R::IGNORADO;
  for (uint32_t i = 0; seq[i]; i++) r = s.digito(seq[i], t0 + i * 300);
  return r;
}

static void test_codigo_valido_e_invalido() {
  TEST_ASSERT_TRUE(Senha::codigoValido("1231"));
  TEST_ASSERT_TRUE(Senha::codigoValido("3"));
  TEST_ASSERT_TRUE(Senha::codigoValido("12312312"));
  TEST_ASSERT_FALSE(Senha::codigoValido(""));
  TEST_ASSERT_FALSE(Senha::codigoValido(nullptr));
  TEST_ASSERT_FALSE(Senha::codigoValido("1240"));
  TEST_ASSERT_FALSE(Senha::codigoValido("123123123"));
  Senha s("9");
  TEST_ASSERT_FALSE(s.valida());
  TEST_ASSERT_EQUAL(R::IGNORADO, s.digito('1', 0));
}

static void test_senha_correta() {
  Senha s("1231");
  TEST_ASSERT_EQUAL_UINT8(4, s.tamanho());
  TEST_ASSERT_EQUAL(R::DIGITANDO, s.digito('1', 0));
  TEST_ASSERT_EQUAL_UINT8(1, s.digitados());
  TEST_ASSERT_EQUAL(R::CORRETA, digita(s, "231", 300));
  TEST_ASSERT_EQUAL_UINT8(0, s.digitados());
}

static void test_senha_errada_conta_erro_e_limpa() {
  Senha s("1231");
  TEST_ASSERT_EQUAL(R::ERRADA, digita(s, "1232", 0));
  TEST_ASSERT_EQUAL_UINT8(1, s.erros());
  TEST_ASSERT_EQUAL_UINT8(0, s.digitados());
  TEST_ASSERT_EQUAL(R::CORRETA, digita(s, "1231", 5000));
  TEST_ASSERT_EQUAL_UINT8(0, s.erros());  // acerto zera erros
}

static void test_bloqueia_apos_tres_erros() {
  Senha s("12", 3);
  TEST_ASSERT_EQUAL(R::ERRADA, digita(s, "11", 0));
  TEST_ASSERT_EQUAL(R::ERRADA, digita(s, "22", 1000));
  TEST_ASSERT_EQUAL(R::BLOQUEADA, digita(s, "33", 2000));
  TEST_ASSERT_EQUAL_UINT8(0, s.erros());  // contador reinicia depois do bloqueio
}

static void test_digito_invalido_ignorado() {
  Senha s("12");
  TEST_ASSERT_EQUAL(R::IGNORADO, s.digito('4', 0));
  TEST_ASSERT_EQUAL(R::IGNORADO, s.digito('0', 0));
  TEST_ASSERT_EQUAL_UINT8(0, s.digitados());
}

static void test_timeout_descarta_entrada_parcial() {
  Senha s("1231", 3, 5000);
  s.digito('1', 0);
  s.digito('2', 1000);
  TEST_ASSERT_FALSE(s.tick(5999));
  TEST_ASSERT_TRUE(s.tick(6000));
  TEST_ASSERT_EQUAL_UINT8(0, s.digitados());
  TEST_ASSERT_EQUAL_UINT8(0, s.erros());  // timeout não conta como erro
}

static void test_digito_apos_timeout_comeca_do_zero() {
  Senha s("1231", 3, 5000);
  s.digito('3', 0);           // toque acidental
  TEST_ASSERT_EQUAL(R::CORRETA, digita(s, "1231", 10000));
}

static void test_reinicia_zera_erros() {
  Senha s("12");
  digita(s, "11", 0);
  s.digito('1', 1000);
  s.reinicia();
  TEST_ASSERT_EQUAL_UINT8(0, s.erros());
  TEST_ASSERT_EQUAL_UINT8(0, s.digitados());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_codigo_valido_e_invalido);
  RUN_TEST(test_senha_correta);
  RUN_TEST(test_senha_errada_conta_erro_e_limpa);
  RUN_TEST(test_bloqueia_apos_tres_erros);
  RUN_TEST(test_digito_invalido_ignorado);
  RUN_TEST(test_timeout_descarta_entrada_parcial);
  RUN_TEST(test_digito_apos_timeout_comeca_do_zero);
  RUN_TEST(test_reinicia_zera_erros);
  return UNITY_END();
}
