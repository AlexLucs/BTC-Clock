#include "dns_simples.h"
#include <string.h>

size_t dnsMontarConsulta(uint8_t* b, size_t cap, uint16_t id, const char* host) {
  if (!host || !*host || cap < 12 + 2 + 4) return 0;
  size_t n = 0;
  b[n++] = id >> 8; b[n++] = id & 0xFF;
  b[n++] = 0x01; b[n++] = 0x00;                 // RD (recursão desejada)
  b[n++] = 0; b[n++] = 1;                       // 1 pergunta
  for (int i = 0; i < 6; i++) b[n++] = 0;       // sem respostas, autoridades nem adicionais
  const char* p = host;
  while (*p) {
    const char* f = strchr(p, '.');
    size_t len = f ? (size_t)(f - p) : strlen(p);
    if (len == 0 || len > 63 || n + 1 + len + 5 > cap) return 0;
    b[n++] = (uint8_t)len;
    memcpy(b + n, p, len); n += len;
    p += len;
    if (*p == '.') p++;
  }
  if (n - 12 > 254) return 0;                   // nome completo até 255 bytes
  b[n++] = 0;                                   // fim do nome
  b[n++] = 0; b[n++] = 1;                       // tipo A
  b[n++] = 0; b[n++] = 1;                       // classe IN
  return n;
}

// Pula um nome (rótulos ou ponteiro de compressão). Devolve a posição seguinte ou 0 se inválido.
static size_t pularNome(const uint8_t* b, size_t n, size_t p) {
  for (int rotulos = 0; rotulos < 128; rotulos++) {
    if (p >= n) return 0;
    uint8_t len = b[p];
    if (len == 0) return p + 1;
    if ((len & 0xC0) == 0xC0) return p + 2 <= n ? p + 2 : 0;   // ponteiro: o nome acaba aqui
    if (len & 0xC0) return 0;                                    // tipos de rótulo reservados
    p += 1 + len;
  }
  return 0;
}

static uint16_t u16(const uint8_t* b) { return (uint16_t)((b[0] << 8) | b[1]); }

bool dnsLerResposta(const uint8_t* b, size_t n, uint16_t id, uint8_t ip[4], uint32_t* ttl) {
  if (n < 12 || u16(b) != id) return false;
  if (!(b[2] & 0x80)) return false;            // não é resposta
  if ((b[3] & 0x0F) != 0) return false;        // código de erro (ex.: 3 = nome não existe)
  uint16_t qd = u16(b + 4), an = u16(b + 6);
  size_t p = 12;
  for (uint16_t i = 0; i < qd; i++) {
    p = pularNome(b, n, p);
    if (!p || p + 4 > n) return false;
    p += 4;
  }
  for (uint16_t i = 0; i < an; i++) {
    p = pularNome(b, n, p);
    if (!p || p + 10 > n) return false;
    uint16_t tipo = u16(b + p), classe = u16(b + p + 2), rd = u16(b + p + 8);
    uint32_t t = ((uint32_t)b[p + 4] << 24) | ((uint32_t)b[p + 5] << 16) | ((uint32_t)b[p + 6] << 8) | b[p + 7];
    p += 10;
    if (p + rd > n) return false;
    if (tipo == 1 && classe == 1 && rd == 4) {
      memcpy(ip, b + p, 4);
      if (ttl) *ttl = t;
      return ip[0] != 0;                       // 0.0.0.0: resposta de bloqueio
    }
    p += rd;                                    // CNAME ou outro: segue para o próximo
  }
  return false;
}

bool dnsIpLocal(const uint8_t ip[4]) {
  uint8_t a = ip[0], b = ip[1];
  return a == 0 || a == 10 || a == 127 || a >= 224 || (a == 192 && b == 168) || (a == 172 && (b & 0xF0) == 16) ||
         (a == 169 && b == 254) || (a == 100 && (b & 0xC0) == 64);
}
