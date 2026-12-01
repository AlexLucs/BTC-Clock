// 0.6.5: até 3 gráficos em rodízio, vela em curso pelo preço do miniTicker e abertura do dia.
// Sem Arduino (testado no PC: ferramentas/teste_graficos.cpp).
#pragma once
#include <stdint.h>
#include <string.h>
#include "tela.h"                 // Vela

#define MAX_GRAF 3

// Vela em curso pelo preço (miniTicker, ~1 por segundo), sem velas no stream. t = hora do preço (s, UTC).
// Mesmo intervalo da última vela: máxima, mínima e fechamento. Intervalo seguinte: vela nova com o preço
// (as velas sem negócio no meio ficam de fora, como na Binance). Sem velas ainda (histórico pendente) ou
// preço de antes da última vela: nada muda. Devolve true se mudou algo.
static inline bool velaPorPreco(Vela* v, uint8_t& n, uint8_t max, uint32_t seg, uint32_t t, float p) {
  if (!n || !seg || p <= 0) return false;
  uint32_t ini = t - t % seg;
  Vela& u = v[n - 1];
  if (ini == u.t) {
    bool mudou = p != u.c || p > u.h || p < u.l;
    if (p > u.h) u.h = p;
    if (p < u.l) u.l = p;
    u.c = p;
    return mudou;
  }
  if (ini < u.t) return false;
  if (n >= max) { memmove(v, v + 1, sizeof(Vela) * (max - 1)); n = max - 1; }
  v[n++] = Vela{ini, p, p, p, p};
  return true;
}

// Períodos marcados (bits de "mascara", posição na tabela) em ordem de duração (n × seg), no máximo
// MAX_GRAF (os mais curtos ficam). Empate: a posição menor primeiro. Devolve quantos.
static inline uint8_t ordenarPeriodos(uint8_t mascara, const uint32_t* duracao, uint8_t nPer, uint8_t* out) {
  uint8_t k = 0;
  for (uint8_t i = 0; i < nPer && i < 8; i++) {
    if (!(mascara & (1u << i))) continue;
    uint8_t j = k < MAX_GRAF ? k++ : MAX_GRAF;     // j = posição de inserção (MAX_GRAF = fora, se for o maior)
    while (j > 0 && duracao[out[j - 1]] > duracao[i]) {
      if (j < MAX_GRAF) out[j] = out[j - 1];
      j--;
    }
    if (j < MAX_GRAF) out[j] = i;
  }
  return k;
}

static inline uint8_t contarBits(uint8_t m) { uint8_t c = 0; while (m) { c += m & 1; m >>= 1; } return c; }

// Início do dia local (s, UTC) que contém t; fusoS = deslocamento do fuso (Brasília: -3 h = -10800).
static inline uint32_t meiaNoiteLocal(uint32_t t, int32_t fusoS) {
  int64_t l = (int64_t)t + fusoS;
  return (uint32_t)(l - l % 86400 - fusoS);
}

// Sequência do rodízio: PASSO_PRINCIPAL ou o índice do gráfico (0..nG-1). Com a Principal intercalada:
// P, G0, P, G1, P, G2; sem: P, G0, G1, G2. Só a Principal ou só os gráficos: sem P / sem gráficos.
#define PASSO_PRINCIPAL 0xFF
static inline uint8_t seqRodizio(bool lp, bool lg, uint8_t nG, bool intercalar, uint8_t* seq) {
  uint8_t k = 0;
  if (!lg || !nG) { if (lp) seq[k++] = PASSO_PRINCIPAL; return k; }
  if (lp && !intercalar) seq[k++] = PASSO_PRINCIPAL;
  for (uint8_t i = 0; i < nG; i++) {
    if (lp && intercalar) seq[k++] = PASSO_PRINCIPAL;
    seq[k++] = i;
  }
  return k;
}

// Gráfico que fornece as velas de outro, sem pedido próprio: mesmo intervalo da Binance e mais velas (ou
// igual e posição menor). As últimas "n" velas dele são as do outro (ex.: 4 h = as 16 últimas do 6 h).
// -1 = nenhum (o gráfico pede o próprio histórico). iv: texto do intervalo de cada gráfico; n: velas.
static inline int8_t fonteVelas(uint8_t g, uint8_t nG, const char* const* iv, const uint8_t* n) {
  int8_t melhor = -1;
  for (uint8_t j = 0; j < nG; j++) {
    if (j == g || strcmp(iv[j], iv[g])) continue;
    if (n[j] < n[g] || (n[j] == n[g] && j > g)) continue;
    if (melhor < 0 || n[j] > n[(uint8_t)melhor]) melhor = (int8_t)j;
  }
  return melhor;
}

// Copia as últimas "max" velas de uma fonte (fonteVelas). Devolve quantas.
static inline uint8_t copiarUltimas(Vela* dst, uint8_t max, const Vela* src, uint8_t nSrc) {
  uint8_t k = nSrc < max ? nSrc : max;
  memcpy(dst, src + (nSrc - k), sizeof(Vela) * k);
  return k;
}

// Gráficos em uso: o período (posição em PERIODOS; GRAF_VAZIO = posição livre), as velas e se falta o
// histórico. Fica fixo na RAM (MAX_GRAF × ~0,5 KB), fora do heap.
#define GRAF_VAZIO 0xFF
#ifndef MAX_VELAS_GRAF
#define MAX_VELAS_GRAF 24
#endif
struct Grafico { uint8_t per, n; bool precisa; Vela v[MAX_VELAS_GRAF]; };

static inline void trocarGraf(Grafico* g, uint8_t a, uint8_t b) {   // byte a byte: sem ~0,5 KB na pilha
  uint8_t* x = (uint8_t*)&g[a]; uint8_t* y = (uint8_t*)&g[b];
  for (size_t i = 0; i < sizeof(Grafico); i++) { uint8_t t = x[i]; x[i] = y[i]; y[i] = t; }
}

// Põe os gráficos na ordem "ord" (k períodos, já em ordem de duração), mantendo as velas dos que já
// estavam. Os novos ficam sem velas e com "precisa". Devolve os bits das posições novas.
static inline uint8_t reordenarGraficos(Grafico* g, uint8_t& nG, const uint8_t* ord, uint8_t k) {
  for (uint8_t s = nG; s < MAX_GRAF; s++) { g[s].per = GRAF_VAZIO; g[s].n = 0; g[s].precisa = false; }
  uint8_t novos = 0;
  for (uint8_t i = 0; i < k; i++) {
    int8_t j = -1;
    for (uint8_t s = i; s < MAX_GRAF; s++) if (g[s].per == ord[i]) { j = (int8_t)s; break; }
    if (j < 0) {                           // posição livre: vazia ou com um período que saiu
      for (uint8_t s = i; s < MAX_GRAF && j < 0; s++) {
        bool fica = false;
        for (uint8_t q = 0; q < k; q++) if (g[s].per == ord[q]) fica = true;
        if (!fica) j = (int8_t)s;
      }
      if (j < 0) return novos;             // não acontece (k ≤ MAX_GRAF)
      for (uint8_t s = (uint8_t)j; s > i; s--) trocarGraf(g, s, s - 1);   // desce mantendo a ordem dos outros
      g[i].per = ord[i]; g[i].n = 0; g[i].precisa = true;
      novos |= (uint8_t)(1u << i);
    } else {
      for (uint8_t s = (uint8_t)j; s > i; s--) trocarGraf(g, s, s - 1);
    }
  }
  for (uint8_t s = k; s < MAX_GRAF; s++) { g[s].per = GRAF_VAZIO; g[s].n = 0; g[s].precisa = false; }
  nG = k;
  return novos;
}
