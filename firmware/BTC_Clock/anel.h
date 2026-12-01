// Buffer circular de texto para o log: linhas de tamanho variável separadas por '\n'.
// Quando falta espaço, as linhas mais antigas saem inteiras. Sem Arduino (testado no PC).
#pragma once
#include <stddef.h>
#include <string.h>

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

  // Entrega o conteúdo em até 2 pedaços contíguos (da linha mais antiga à mais nova)
  template <typename F> void percorrer(F f) const {
    if (!n) return;
    size_t a = CAP - ini < n ? CAP - ini : n;
    f(b + ini, a);
    if (a < n) f(b, n - a);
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
