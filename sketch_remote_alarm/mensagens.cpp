#include "mensagens.h"
#include <stdio.h>

void formataDuracao(uint32_t s, char* buf, size_t tam) {
  const uint32_t d = s / 86400;
  s %= 86400;
  if (d) snprintf(buf, tam, "%lud %02lu:%02lu:%02lu", (unsigned long)d, (unsigned long)(s / 3600),
                  (unsigned long)(s / 60 % 60), (unsigned long)(s % 60));
  else snprintf(buf, tam, "%02lu:%02lu:%02lu", (unsigned long)(s / 3600), (unsigned long)(s / 60 % 60),
                (unsigned long)(s % 60));
}

bool formataAlerta(char* buf, size_t tam, Acao acao, const char* local, uint16_t disparos, uint32_t uptimeS) {
  const char* titulo;
  switch (acao) {
    case Acao::DISPARAR:        titulo = "\xF0\x9F\x9A\xA8 ALARME DISPARADO"; break;          // 🚨
    case Acao::REDISPARAR:      titulo = "\xF0\x9F\x9A\xA8 NOVA INTRUSAO (alarme silenciado)"; break;
    case Acao::SILENCIAR:       titulo = "\xF0\x9F\x94\x95 Sirene silenciada, alarme segue ativo"; break;  // 🔕
    case Acao::DESARMAR:        titulo = "\xE2\x9C\x85 Alarme desarmado com senha"; break;   // ✅
    case Acao::VIGIAR:          titulo = "\xF0\x9F\x9B\xA1 Alarme armado"; break;            // 🛡
    case Acao::ABORTAR_ARMACAO: titulo = "\xE2\x9A\xA0 Falha ao armar: feixe nao chega no sensor"; break;  // ⚠
    default: return false;
  }
  char dur[20];
  formataDuracao(uptimeS, dur, sizeof dur);
  const int n = snprintf(buf, tam, "%s\nLocal: %s\nDisparos: %u\nLigado ha: %s", titulo,
                         (local && *local) ? local : "-", (unsigned)disparos, dur);
  return n > 0 && (size_t)n < tam;
}

size_t urlEncode(const char* in, char* out, size_t tam) {
  static const char HEXA[] = "0123456789ABCDEF";
  size_t j = 0;
  for (const unsigned char* p = (const unsigned char*)in; *p; p++) {
    const unsigned char c = *p;
    const bool livre = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
                       c == '-' || c == '_' || c == '.' || c == '~';
    if (livre) {
      if (j + 1 >= tam) return 0;
      out[j++] = (char)c;
    } else {
      if (j + 3 >= tam) return 0;
      out[j++] = '%';
      out[j++] = HEXA[c >> 4];
      out[j++] = HEXA[c & 0x0F];
    }
  }
  if (j >= tam) return 0;
  out[j] = '\0';
  return j;
}
