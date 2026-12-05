// Estatísticas compactas para o Diagnóstico (0.4.7): percentis (P50, P95) e extremos de uma série,
// sem guardar as amostras. Sem Arduino (testado no PC: ferramentas/teste_estat.cpp).
//
// Histograma de contagens de 16 bits em faixas fixas:
//  - linear: faixas de "passo" a partir de "base" (tensão, sinal, heap);
//  - logarítmica: 4 faixas por oitava a partir de "base" (~19% de largura; tempos de µs a segundos).
// Valores fora das faixas caem na primeira/última, mas o mínimo e o máximo são exatos.
// Quando uma faixa chega a 65535, todas são divididas por 2: séries muito rápidas (volta do loop)
// passam a pesar mais o passado recente; séries lentas valem, na prática, desde a partida.
// O percentil devolve o meio da faixa, limitado ao mínimo e ao máximo reais.
#pragma once
#include <stdint.h>
#include <string.h>

#if defined(PRODUCAO) && PRODUCAO
// 0.7.9: produção: estatísticas vazias (sem memória; as chamadas somem). O Diagnóstico não existe lá.
template <uint8_t NB>
struct Estat {
  static constexpr int32_t minv = 0, maxv = 0;
  constexpr Estat(int32_t, int32_t) {}
  void zerar() {}
  void add(int32_t) {}
  bool vazio() const { return true; }
  int32_t quantil(uint16_t) const { return 0; }
};
#else
template <uint8_t NB>
struct Estat {
  uint16_t c[NB];
  int32_t  minv, maxv;
  uint32_t n;                       // amostras desde zerar() (não sofre a divisão)
  const int32_t base, passo;        // passo 0 = logarítmica (4 faixas por oitava)

  Estat(int32_t b, int32_t p) : base(b), passo(p) { zerar(); }

  void zerar() { memset(c, 0, sizeof c); minv = INT32_MAX; maxv = INT32_MIN; n = 0; }

  uint8_t faixa(int32_t v) const {
    if (v <= base) return 0;
    uint32_t i;
    if (passo) {
      i = (uint32_t)(v - base) / (uint32_t)passo;
    } else {
      uint32_t r = (uint32_t)base, d = (uint32_t)(v - base) + r;   // d = v
      uint8_t o = 0;
      while (o < 31 && d >= (r << 1) && (r << 1) > r) { r <<= 1; o++; }
      i = (uint32_t)o * 4 + (uint32_t)(((uint64_t)(d - r) * 4) / r);
    }
    return i >= NB ? NB - 1 : (uint8_t)i;
  }

  // limites da faixa i: [inicio, inicio + largura)
  void limites(uint8_t i, int64_t& ini, int64_t& larg) const {
    if (passo) { ini = (int64_t)base + (int64_t)i * passo; larg = passo; return; }
    int64_t r = (int64_t)base << (i / 4);
    larg = r / 4; ini = r + larg * (i % 4);
  }

  void add(int32_t v) {
    n++;
    if (v < minv) minv = v;
    if (v > maxv) maxv = v;
    uint8_t i = faixa(v);
    if (c[i] == 0xFFFF) for (uint8_t k = 0; k < NB; k++) c[k] >>= 1;
    c[i]++;
  }

  bool vazio() const { return n == 0; }

  // milesimos de 1 a 999 (500 = P50, 990 = P99, 999 = P99,9)
  int32_t quantil(uint16_t mil) const {
    if (!n) return 0;
    uint32_t total = 0;
    for (uint8_t k = 0; k < NB; k++) total += c[k];
    uint32_t alvo = (uint32_t)(((uint64_t)total * mil + 999) / 1000);
    if (!alvo) alvo = 1;
    uint32_t acum = 0;
    for (uint8_t k = 0; k < NB; k++) {
      acum += c[k];
      if (acum >= alvo) {
        int64_t ini, larg; limites(k, ini, larg);
        int64_t v = ini + larg / 2;
        if (v < minv) v = minv;
        if (v > maxv) v = maxv;
        return (int32_t)v;
      }
    }
    return maxv;
  }
};
#endif
