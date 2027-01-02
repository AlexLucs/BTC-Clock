// Buffer circular de texto para o log: linhas de tamanho variável separadas por '\n'.
// Quando falta espaço, as linhas mais antigas saem inteiras. Sem Arduino (testado no PC).
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>

// 0.8.8: tamanho sem o pedaço de um caractere UTF-8 que o corte de um texto (snprintf) deixou no fim
static inline size_t inteiroUtf8(const char* s, size_t n) {
  size_t i = n, cont = 0;
  while (i && ((uint8_t)s[i - 1] & 0xC0) == 0x80) { i--; cont++; }
  if (!i) return n;
  uint8_t c = (uint8_t)s[i - 1];
  size_t quer = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
  return cont < quer ? i - 1 : n;
}

// Hora de uma linha em 5 bytes, no lugar dos 17 de "[dd/mm hh:mm:ss] ": 7 bits por byte, com o bit alto sempre
// ligado, para nenhum ser igual ao '\n' que separa as linhas. parede = hora certa (UTC, s); senão, segundos ligado.
#define TAM_CARIMBO 5
static inline void carimboGravar(char* p, uint32_t v, bool parede) {
  p[0] = (char)(0x80 | (parede ? 0x10 : 0) | (v >> 28));
  for (int i = 1; i < TAM_CARIMBO; i++) p[i] = (char)(0x80 | ((v >> (28 - 7 * i)) & 0x7F));
}
static inline bool carimboLer(const char* p, uint32_t& v) {   // devolve parede
  v = (uint32_t)(p[0] & 0x0F);
  for (int i = 1; i < TAM_CARIMBO; i++) v = v << 7 | (uint32_t)(p[i] & 0x7F);
  return p[0] & 0x10;
}

template <size_t CAP>
struct AnelTexto {
  char   b[CAP];
  size_t ini = 0;     // início da linha mais antiga
  size_t n = 0;       // bytes em uso

  void acrescentar(const char* s, size_t len) {   // grava s + '\n'
    if (len > CAP - 1) len = CAP - 1;
    while (CAP - n < len + 1) descartarMaisAntiga();
    size_t fim = (ini + n) % CAP;
    for (size_t i = 0; i < len; i++) b[(fim + i) % CAP] = s[i] == '\n' ? ' ' : s[i];
    b[(fim + len) % CAP] = '\n';
    n += len + 1;
  }

  // 0.6.4: entrega linha por linha (com o '\n'), copiada em buf; uma linha maior que cap - 1 sai em
  // pedaços. f recebe (char* linha, size_t len) e pode alterar a cópia.
  template <typename F> void percorrerLinhas(char* buf, size_t cap, F f) const {
    size_t k = 0;
    for (size_t i = 0; i < n; i++) {
      char c = b[(ini + i) % CAP];
      buf[k++] = c;
      if (c == '\n') { f(buf, k); k = 0; continue; }
      if (k == cap - 1) { f(buf, k); k = 0; }
    }
    if (k) f(buf, k);
  }

 private:
  void descartarMaisAntiga() {
    while (n) {
      char c = b[ini];
      ini = (ini + 1) % CAP;
      n--;
      if (c == '\n') return;
    }
  }
};
