#include "ws.h"
#include <string.h>

enum { E_B1, E_B2, E_LEN, E_MASCARA, E_CARGA };

void WsLeitor::reiniciar() { estado = E_B1; n = 0; falta = 0; cortado = false; nCab = 0; }

void WsLeitor::entregar() {
  buf[n] = 0;
  if (aoQuadro) aoQuadro(opcode, fin, buf, n, cortado, ctx);
  estado = E_B1; n = 0; cortado = false;
}

void WsLeitor::alimentar(const uint8_t* p, size_t tam) {
  size_t i = 0;
  while (i < tam) {
    uint8_t b = p[i];
    switch (estado) {
      case E_B1:
        fin = b >> 7; opcode = b & 0x0F;
        estado = E_B2; i++;
        break;
      case E_B2:
        mascarado = b >> 7;
        falta = b & 0x7F;
        nCab = 0; n = 0; cortado = false;
        i++;
        if (falta == 126) { estado = E_LEN; cab[7] = 2; }
        else if (falta == 127) { estado = E_LEN; cab[7] = 8; }
        else estado = mascarado ? E_MASCARA : E_CARGA;
        if (estado == E_LEN) falta = 0;
        if (estado == E_CARGA && falta == 0) entregar();
        break;
      case E_LEN:
        falta = (falta << 8) | b;
        i++;
        if (++nCab == cab[7]) {
          nCab = 0;
          estado = mascarado ? E_MASCARA : E_CARGA;
          if (estado == E_CARGA && falta == 0) entregar();
        }
        break;
      case E_MASCARA:   // servidor não deveria mascarar; aceito assim mesmo
        mascara[nCab++] = b;
        i++;
        if (nCab == 4) { nCab = 0; estado = E_CARGA; if (falta == 0) entregar(); }
        break;
      case E_CARGA: {
        size_t k = tam - i;
        if (k > falta) k = (size_t)falta;
        for (size_t j = 0; j < k; j++) {
          uint8_t c = p[i + j];
          if (mascarado) c ^= mascara[(n + j) & 3];
          if (n + j < WS_MAX_CARGA) buf[n + j] = (char)c;
        }
        size_t novo = n + k;
        if (novo > WS_MAX_CARGA) { cortado = true; n = WS_MAX_CARGA; }
        else n = (uint16_t)novo;
        // com carga cortada, n para no limite, mas a máscara usa a posição real
        i += k;
        falta -= k;
        if (falta == 0) entregar();
        break;
      }
    }
  }
}

size_t wsMontar(uint8_t* out, size_t cap, uint8_t opcode, const uint8_t* dados, size_t n, uint32_t mascara) {
  size_t cab = n < 126 ? 6 : 8;
  if (n > 0xFFFF || cab + n > cap) return 0;
  size_t o = 0;
  out[o++] = (uint8_t)(0x80 | opcode);
  if (n < 126) out[o++] = (uint8_t)(0x80 | n);
  else { out[o++] = 0x80 | 126; out[o++] = (uint8_t)(n >> 8); out[o++] = (uint8_t)n; }
  uint8_t m[4] = {(uint8_t)(mascara >> 24), (uint8_t)(mascara >> 16), (uint8_t)(mascara >> 8), (uint8_t)mascara};
  memcpy(out + o, m, 4); o += 4;
  for (size_t j = 0; j < n; j++) out[o + j] = dados[j] ^ m[j & 3];
  return o + n;
}

void wsBase64(const uint8_t* in, size_t n, char* out) {
  static const char T[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  size_t o = 0;
  for (size_t i = 0; i < n; i += 3) {
    uint32_t v = (uint32_t)in[i] << 16;
    if (i + 1 < n) v |= (uint32_t)in[i + 1] << 8;
    if (i + 2 < n) v |= in[i + 2];
    out[o++] = T[(v >> 18) & 63];
    out[o++] = T[(v >> 12) & 63];
    out[o++] = i + 1 < n ? T[(v >> 6) & 63] : '=';
    out[o++] = i + 2 < n ? T[v & 63] : '=';
  }
  out[o] = 0;
}
