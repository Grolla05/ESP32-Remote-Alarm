#include "senha.h"

static bool digitoValido(char d) { return d >= '1' && d <= '3'; }

bool Senha::codigoValido(const char* codigo) {
  if (!codigo) return false;
  uint8_t n = 0;
  for (; codigo[n]; n++) {
    if (n >= MAX_DIGITOS || !digitoValido(codigo[n])) return false;
  }
  return n > 0;
}

Senha::Senha(const char* codigo, uint8_t maxErros, uint32_t timeoutMs)
    : codigo_{}, entrada_{}, tamanho_(0), digitados_(0), erros_(0),
      maxErros_(maxErros ? maxErros : 1), timeout_(timeoutMs), ultimaTecla_(0) {
  if (!codigoValido(codigo)) return;  // tamanho_ = 0 -> valida() == false
  while (codigo[tamanho_]) {
    codigo_[tamanho_] = codigo[tamanho_];
    tamanho_++;
  }
}

Senha::Resultado Senha::digito(char d, uint32_t agora) {
  if (!valida() || !digitoValido(d)) return Resultado::IGNORADO;
  tick(agora);
  ultimaTecla_ = agora;
  entrada_[digitados_++] = d;
  if (digitados_ < tamanho_) return Resultado::DIGITANDO;

  uint8_t diferenca = 0;  // tempo constante: sempre percorre tudo
  for (uint8_t i = 0; i < tamanho_; i++) diferenca |= (uint8_t)(entrada_[i] ^ codigo_[i]);
  digitados_ = 0;
  if (diferenca == 0) {
    erros_ = 0;
    return Resultado::CORRETA;
  }
  if (++erros_ >= maxErros_) {
    erros_ = 0;
    return Resultado::BLOQUEADA;
  }
  return Resultado::ERRADA;
}

bool Senha::tick(uint32_t agora) {
  if (digitados_ == 0 || (uint32_t)(agora - ultimaTecla_) < timeout_) return false;
  digitados_ = 0;
  return true;
}
