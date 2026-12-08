#pragma once
// Texto dos alertas e codificação para o corpo do POST do Telegram, C++ puro.
#include <stddef.h>
#include <stdint.h>
#include "fsm_alarme.h"

// Monta a mensagem de alerta para a ação (DISPARAR, REDISPARAR, SILENCIAR, DESARMAR,
// VIGIAR, ABORTAR_ARMACAO). Retorna false se a ação não gera alerta ou o buffer é pequeno.
// local: nome do ambiente (ex. "Sala"); uptimeS: segundos desde o boot.
bool formataAlerta(char* buf, size_t tam, Acao acao, const char* local,
                   uint16_t disparos, uint32_t uptimeS);

// Codifica para application/x-www-form-urlencoded (RFC 3986 unreserved passam direto,
// espaço vira %20, UTF-8 vira %XX por byte). Retorna o tamanho escrito, ou 0 se não coube.
size_t urlEncode(const char* entrada, char* saida, size_t tam);

// Formata segundos como "1d 02:03:04" ou "02:03:04".
void formataDuracao(uint32_t segundos, char* buf, size_t tam);
