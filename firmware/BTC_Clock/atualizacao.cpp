// 0.7.2: ver atualizacao.h
#include "atualizacao.h"
#include <string.h>
#include <stdlib.h>

#ifndef TESTE_PC
#include <StackThunk.h>
// A verificação RSA (br_rsa_i15) usa ~1–2 KB de pilha: roda na pilha própria da BearSSL (6 KB,
// reservada na partida), como o TLS, e não na do loop (mínima de ~1,3 KB livre).
make_stack_thunk(atuRsa);
extern "C" int thunk_atuRsa(const uint8_t* sig, const uint8_t* hash32, const br_rsa_public_key* pk);
int atuRsaPilha(const uint8_t* sig, const uint8_t* hash32, const br_rsa_public_key* pk) { return thunk_atuRsa(sig, hash32, pk); }
#else
int atuRsaPilha(const uint8_t* sig, const uint8_t* hash32, const br_rsa_public_key* pk) { return atuRsa(sig, hash32, pk); }
#endif

extern "C" int atuRsa(const uint8_t* sig, const uint8_t* hash32, const br_rsa_public_key* pk) {
  unsigned char h[32];
  if (!br_rsa_i15_pkcs1_vrfy(sig, pk->nlen, BR_HASH_OID_SHA256, sizeof h, pk, h)) return 0;
  return memcmp(h, hash32, sizeof h) == 0;
}

const char* atuErroTexto(AtuErro e) {
  switch (e) {
    case ATU_OK: return "ok";
    case ATU_FORMATO: return "manifesto mal formado";
    case ATU_ASSINATURA: return "assinatura inválida";
    case ATU_PRODUTO: return "não é do BTC Clock";
  }
  return "?";
}

static int b64v(char c) {
  if (c >= 'A' && c <= 'Z') return c - 'A';
  if (c >= 'a' && c <= 'z') return c - 'a' + 26;
  if (c >= '0' && c <= '9') return c - '0' + 52;
  if (c == '+') return 62;
  if (c == '/') return 63;
  return -1;
}

// Base64 com '=' no fim; devolve o nº de bytes ou -1
static int b64Decodificar(const char* s, size_t n, uint8_t* out, size_t max) {
  if (n % 4) return -1;
  size_t k = 0;
  for (size_t i = 0; i < n; i += 4) {
    int v[4], pad = 0;
    for (int j = 0; j < 4; j++) {
      char c = s[i + j];
      if (c == '=' && i + 4 == n && j >= 2) { v[j] = 0; pad++; continue; }
      if (pad) return -1;
      if ((v[j] = b64v(c)) < 0) return -1;
    }
    uint32_t x = (uint32_t)v[0] << 18 | (uint32_t)v[1] << 12 | (uint32_t)v[2] << 6 | (uint32_t)v[3];
    uint8_t b[3] = {(uint8_t)(x >> 16), (uint8_t)(x >> 8), (uint8_t)x};
    // 0.8.6: sobras de bits antes do "=" têm de ser zero (senão dois textos dariam a mesma assinatura)
    for (int j = 3 - pad; j < 3; j++) if (b[j]) return -1;
    for (int j = 0; j < 3 - pad; j++) { if (k >= max) return -1; out[k++] = b[j]; }
  }
  return (int)k;
}

static bool soDigitos(const char* p, size_t n, uint32_t& v) {
  if (!n || n > 9) return false;
  v = 0;
  for (size_t i = 0; i < n; i++) { if (p[i] < '0' || p[i] > '9') return false; v = v * 10 + (uint32_t)(p[i] - '0'); }
  return true;
}

static bool versaoValida(const char* p, size_t n) {
  int partes = 0; size_t dig = 0;
  for (size_t i = 0; i <= n; i++) {
    if (i == n || p[i] == '.') { if (!dig || dig > 3) return false; partes++; dig = 0; continue; }
    if (p[i] < '0' || p[i] > '9') return false;
    dig++;
  }
  return partes == 3;
}

static int hexv(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  return -1;
}

AtuErro manifestoLer(const char* txt, size_t n, const br_rsa_public_key& pk, Manifesto& m) {
  static const char* const CHAVES[] = {"produto", "versao", "tamanho", "sha256", "arquivo", "config", "publicado", "notas"};
  memset(&m, 0, sizeof m);
  if (n < 40 || n > ATU_MAX_MANIFESTO || txt[n - 1] != '\n') return ATU_FORMATO;
  const char* p = txt;
  const char* fim = txt + n;
  for (size_t c = 0; c < sizeof CHAVES / sizeof CHAVES[0]; c++) {
    size_t kl = strlen(CHAVES[c]);
    if ((size_t)(fim - p) < kl + 2 || memcmp(p, CHAVES[c], kl) || p[kl] != '=') return ATU_FORMATO;
    const char* v = p + kl + 1;
    const char* nl = (const char*)memchr(v, '\n', (size_t)(fim - v));
    if (!nl) return ATU_FORMATO;
    size_t vl = (size_t)(nl - v);
    if (memchr(v, '\r', vl) || memchr(v, 0, vl)) return ATU_FORMATO;
    uint32_t x;
    switch (c) {
      case 0: if (vl != 9 || memcmp(v, "BTC Clock", 9)) return ATU_PRODUTO; break;
      case 1: if (!versaoValida(v, vl) || vl >= sizeof m.versao) return ATU_FORMATO; memcpy(m.versao, v, vl); break;
      case 2: if (!soDigitos(v, vl, x) || !x) return ATU_FORMATO; m.tamanho = x; break;
      case 3:
        if (vl != 64) return ATU_FORMATO;
        for (int i = 0; i < 32; i++) {
          int a = hexv(v[2 * i]), b = hexv(v[2 * i + 1]);
          if (a < 0 || b < 0) return ATU_FORMATO;
          m.sha256[i] = (uint8_t)(a << 4 | b);
        }
        break;
      case 4: if (!vl || vl >= sizeof m.arquivo || memchr(v, '/', vl)) return ATU_FORMATO; memcpy(m.arquivo, v, vl); break;
      case 5: if (!soDigitos(v, vl, x) || x > 65535) return ATU_FORMATO; m.config = (uint16_t)x; break;
      case 6: if (vl >= sizeof m.publicado) return ATU_FORMATO; memcpy(m.publicado, v, vl); break;
      case 7: if (vl > ATU_MAX_NOTAS) return ATU_FORMATO; memcpy(m.notas, v, vl); break;
    }
    p = nl + 1;
  }
  // assinatura: última linha
  const char* corpoFim = p;
  if ((size_t)(fim - p) < 12 || memcmp(p, "assinatura=", 11)) return ATU_FORMATO;
  const char* s = p + 11;
  size_t sl = (size_t)(fim - 1 - s);
  if (memchr(s, '\n', sl)) return ATU_FORMATO;
  uint8_t sig[512];
  int k = b64Decodificar(s, sl, sig, sizeof sig);
  if (k <= 0 || (size_t)k != pk.nlen) return ATU_ASSINATURA;
  br_sha256_context h;
  uint8_t hash[32];
  br_sha256_init(&h);
  br_sha256_update(&h, txt, (size_t)(corpoFim - txt));
  br_sha256_out(&h, hash);
  if (!atuRsaPilha(sig, hash, &pk)) return ATU_ASSINATURA;
  return ATU_OK;
}

static bool lerVersao(const char* s, uint32_t v[3]) {
  for (int i = 0; i < 3; i++) {
    if (*s < '0' || *s > '9') return false;
    v[i] = 0;
    int d = 0;
    while (*s >= '0' && *s <= '9') { v[i] = v[i] * 10 + (uint32_t)(*s++ - '0'); if (++d > 3) return false; }
    if (i < 2) { if (*s != '.') return false; s++; }
  }
  return *s == 0;
}

int versaoComparar(const char* a, const char* b) {
  uint32_t x[3], y[3];
  if (!lerVersao(a, x) || !lerVersao(b, y)) return -2;
  for (int i = 0; i < 3; i++) if (x[i] != y[i]) return x[i] < y[i] ? -1 : 1;
  return 0;
}

bool urlDividir(const char* url, char* host, size_t nh, const char** caminho) {
  if (strncmp(url, "https://", 8)) return false;
  const char* h = url + 8;
  const char* barra = strchr(h, '/');
  if (!barra) return false;
  size_t hl = (size_t)(barra - h);
  if (!hl || hl >= nh) return false;
  for (size_t i = 0; i < hl; i++) {
    char c = h[i];
    if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.' || c == '-')) return false;   // sem porta nem usuário
  }
  memcpy(host, h, hl); host[hl] = 0;
  *caminho = barra;
  return true;
}
