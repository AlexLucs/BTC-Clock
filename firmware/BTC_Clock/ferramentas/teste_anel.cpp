// Teste do buffer circular do log: g++ -O2 -I.. teste_anel.cpp -o teste_anel
#include "../anel.h"
#include <stdio.h>
#include <string>
#include <deque>
#include <stdlib.h>

static int falhas = 0;
#define CONFERE(c, m) do { if (!(c)) { printf("FALHOU: %s\n", m); falhas++; } } while (0)

template <size_t C> static std::string conteudo(const AnelTexto<C>& a) {
  std::string s;
  char l[64]; a.percorrerLinhas(l, sizeof l, [&](char* p, size_t k) { s.append(p, k); });
  return s;
}

int main() {
  AnelTexto<100> a;
  CONFERE(conteudo(a).empty(), "vazio");
  a.acrescentar("abc", 3);
  CONFERE(conteudo(a) == "abc\n", "uma linha");
  // referência: guarda as linhas mais recentes que cabem em 100 B
  srand(5);
  std::deque<std::string> ref;
  size_t uso = 0;
  AnelTexto<100> b;
  for (int i = 0; i < 2000; i++) {
    int len = rand() % 60;
    std::string l;
    for (int k = 0; k < len; k++) l += (char)('a' + rand() % 26);
    b.acrescentar(l.data(), l.size());
    ref.push_back(l); uso += l.size() + 1;
    while (uso > 100) { uso -= ref.front().size() + 1; ref.pop_front(); }
    std::string esperado;
    for (auto& x : ref) esperado += x + "\n";
    if (conteudo(b) != esperado) { CONFERE(false, "igual à referência"); break; }
    // 0.6.4: percorrerLinhas dá o mesmo conteúdo, uma linha por chamada (buffer grande) ou em pedaços
    std::string pl, pp; bool linhaInteira = true; size_t nl = 0;
    char buf[64], pq[8];
    b.percorrerLinhas(buf, sizeof buf, [&](char* p, size_t k) { pl.append(p, k); nl++; if (!k || p[k - 1] != '\n') linhaInteira = false; });
    b.percorrerLinhas(pq, sizeof pq, [&](char* p, size_t k) { if (k > sizeof pq - 1) linhaInteira = false; pp.append(p, k); });
    if (pl != esperado || pp != esperado || !linhaInteira || nl != ref.size()) { CONFERE(false, "percorrerLinhas"); break; }
  }
  // linha maior que o buffer: guarda o começo dela, sozinha
  AnelTexto<16> c;
  c.acrescentar("0123456789abcdefghij", 20);
  CONFERE(conteudo(c) == std::string("0123456789abcde\n"), "linha grande cortada");
  c.acrescentar("x\ny", 3);
  CONFERE(conteudo(c).find("x y\n") != std::string::npos, "quebra de linha interna vira espaço");
  // 0.8.8: o corte no meio de um acento (ou do "…") tira o caractere inteiro
  CONFERE(inteiroUtf8("ação", 6) == 6 && inteiroUtf8("ação", 2) == 1 && inteiroUtf8("ação", 3) == 3, "corte em acento");
  CONFERE(inteiroUtf8("a…", 2) == 1 && inteiroUtf8("a…", 3) == 1 && inteiroUtf8("a…", 4) == 4, "corte em 3 bytes");
  CONFERE(inteiroUtf8("", 0) == 0 && inteiroUtf8("abc", 3) == 3, "sem acento");
  // Hora da linha em 5 bytes: ida e volta, sem byte que o anel confunda com o fim da linha
  for (uint32_t v : {0u, 5u, 10u, 127u, 128u, 0x0A0A0A0Au, 1798407085u, 0x7FFFFFFFu, 0xFFFFFFFFu})
    for (bool parede : {false, true}) {
      char h[TAM_CARIMBO + 1] = {}; h[TAM_CARIMBO] = 'z';
      carimboGravar(h, v, parede);
      uint32_t w = 1; bool q = carimboLer(h, w);
      CONFERE(w == v && q == parede, "carimbo: ida e volta");
      CONFERE(!memchr(h, '\n', TAM_CARIMBO) && h[TAM_CARIMBO] == 'z', "carimbo: sem quebra de linha e só 5 bytes");
    }
  printf(falhas ? "%d falha(s)\n" : "todos os testes passaram\n", falhas);
  return falhas != 0;
}
