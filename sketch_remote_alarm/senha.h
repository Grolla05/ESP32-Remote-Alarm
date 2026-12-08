#pragma once
// Senha simples digitada por botões (dígitos '1', '2', '3'), C++ puro.
// - Confere automaticamente quando o número de dígitos chega no tamanho da senha.
// - Entrada parcial é descartada após `timeoutMs` sem tecla (evita lixo de toque acidental).
// - Comparação em tempo constante (não vaza quantos dígitos acertou).
// - Depois de `maxErros` erros seguidos retorna BLOQUEADA (o alarme trata como sabotagem).
#include <stdint.h>

class Senha {
 public:
  static const uint8_t MAX_DIGITOS = 8;
  enum class Resultado : uint8_t { IGNORADO, DIGITANDO, CORRETA, ERRADA, BLOQUEADA };

  Senha(const char* codigo, uint8_t maxErros = 3, uint32_t timeoutMs = 5000);

  // true se o código configurado é válido (1..8 dígitos, só '1'..'3').
  bool valida() const { return tamanho_ > 0; }

  Resultado digito(char d, uint32_t agora);
  // Descarta entrada parcial após o timeout. Retorna true se descartou.
  bool tick(uint32_t agora);
  void limpaEntrada() { digitados_ = 0; }
  void reinicia() { digitados_ = 0; erros_ = 0; }

  uint8_t digitados() const { return digitados_; }
  uint8_t tamanho() const { return tamanho_; }
  uint8_t erros() const { return erros_; }

  static bool codigoValido(const char* codigo);

 private:
  char     codigo_[MAX_DIGITOS];
  char     entrada_[MAX_DIGITOS];
  uint8_t  tamanho_;
  uint8_t  digitados_;
  uint8_t  erros_;
  uint8_t  maxErros_;
  uint32_t timeout_;
  uint32_t ultimaTecla_;
};
