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

// 0.7.7: gráficos numa lista livre de até MAX_GRAF (período, par). Ordem na tela: duração (n × seg) do
// período; empate (o mesmo período com pares diferentes): a ordem da lista. Devolve em ord os índices da
// lista na ordem da tela.
static inline void ordenarGraficos(const uint8_t* per, uint8_t n, const uint32_t* duracao, uint8_t* ord) {
  for (uint8_t i = 0; i < n; i++) {
    uint8_t j = i;
    while (j > 0 && duracao[per[ord[j - 1]]] > duracao[per[i]]) { ord[j] = ord[j - 1]; j--; }
    ord[j] = i;
  }
}

static inline uint8_t contarBits(uint8_t m) { uint8_t c = 0; while (m) { c += m & 1; m >>= 1; } return c; }

// Início do dia local (s, UTC) que contém t; fusoS = deslocamento do fuso (Brasília: -3 h = -10800).
static inline uint32_t meiaNoiteLocal(uint32_t t, int32_t fusoS) {
  int64_t l = (int64_t)t + fusoS;
  return (uint32_t)(l - l % 86400 - fusoS);
}

// Sequência do rodízio: PASSO_PRINCIPAL | i (Principal do i-ésimo par dela) ou o índice do gráfico
// (0..nG-1, já na ordem da tela). 0.7.7: até 3 pares na Principal.
//   Sem intercalar: P1, P2, P3, G1, G2, G3.
//   Intercalada (Leon, 04/12): cada par da Principal seguido dos gráficos dele, com a Principal antes de
//   cada um: P(BTC), G BTC, P(BTC), G BTC, P(ETH), G ETH...; um par sem gráfico aparece uma vez; gráficos
//   de um par que não está na Principal vão no fim, cada um depois da Principal do 1º par.
//   Com um par só, igual à 0.6.5: P, G1, P, G2, P, G3.
// Só a Principal ou só os gráficos: sem gráficos / sem P. seq precisa de MAX_SEQ posições.
#define PASSO_PRINCIPAL 0x80
#define MAX_SEQ (3 * MAX_GRAF + 3)
static inline uint8_t seqRodizio(bool lp, bool lg, uint8_t nP, const uint8_t* parP, uint8_t nG, const uint8_t* parG,
                                 bool intercalar, uint8_t* seq) {
  uint8_t k = 0;
  if (!nP) lp = false;
  if (!lg || !nG) { if (lp) for (uint8_t i = 0; i < nP; i++) seq[k++] = (uint8_t)(PASSO_PRINCIPAL | i); return k; }
  if (!lp) { for (uint8_t g = 0; g < nG; g++) seq[k++] = g; return k; }
  if (!intercalar) {
    for (uint8_t i = 0; i < nP; i++) seq[k++] = (uint8_t)(PASSO_PRINCIPAL | i);
    for (uint8_t g = 0; g < nG; g++) seq[k++] = g;
    return k;
  }
  bool usado[MAX_GRAF] = {false};
  for (uint8_t i = 0; i < nP; i++) {
    bool algum = false;
    for (uint8_t g = 0; g < nG; g++) {
      if (usado[g] || parG[g] != parP[i]) continue;
      seq[k++] = (uint8_t)(PASSO_PRINCIPAL | i); seq[k++] = g; usado[g] = true; algum = true;
    }
    if (!algum) seq[k++] = (uint8_t)(PASSO_PRINCIPAL | i);
  }
  for (uint8_t g = 0; g < nG; g++) if (!usado[g]) { seq[k++] = PASSO_PRINCIPAL; seq[k++] = g; }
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
struct Grafico { uint8_t per, n; bool precisa; uint8_t par; Vela v[MAX_VELAS_GRAF]; };   // 0.7.7: par (posição na tabela)

static inline void trocarGraf(Grafico* g, uint8_t a, uint8_t b) {   // byte a byte: sem ~0,5 KB na pilha
  uint8_t* x = (uint8_t*)&g[a]; uint8_t* y = (uint8_t*)&g[b];
  for (size_t i = 0; i < sizeof(Grafico); i++) { uint8_t t = x[i]; x[i] = y[i]; y[i] = t; }
}

// Põe os gráficos na ordem (per[i], par[i]) (k gráficos, já na ordem da tela), mantendo as velas dos
// que já estavam (mesmo período e mesmo par). Os novos ficam sem velas e com "precisa". Devolve os bits
// das posições novas.
static inline uint8_t reordenarGraficos(Grafico* g, uint8_t& nG, const uint8_t* per, const uint8_t* par, uint8_t k) {
  for (uint8_t s = nG; s < MAX_GRAF; s++) { g[s].per = GRAF_VAZIO; g[s].n = 0; g[s].precisa = false; }
  uint8_t novos = 0;
  for (uint8_t i = 0; i < k; i++) {
    int8_t j = -1;
    for (uint8_t s = i; s < MAX_GRAF; s++) if (g[s].per == per[i] && g[s].par == par[i]) { j = (int8_t)s; break; }
    if (j < 0) {                           // posição livre: vazia ou com um gráfico que saiu
      for (uint8_t s = i; s < MAX_GRAF && j < 0; s++) {
        bool fica = false;
        for (uint8_t q = 0; q < k; q++) if (g[s].per == per[q] && g[s].par == par[q]) fica = true;
        if (!fica) j = (int8_t)s;
      }
      if (j < 0) return novos;             // não acontece (k ≤ MAX_GRAF)
      for (uint8_t s = (uint8_t)j; s > i; s--) trocarGraf(g, s, s - 1);   // desce mantendo a ordem dos outros
      g[i].per = per[i]; g[i].par = par[i]; g[i].n = 0; g[i].precisa = true;
      novos |= (uint8_t)(1u << i);
    } else {
      for (uint8_t s = (uint8_t)j; s > i; s--) trocarGraf(g, s, s - 1);
    }
  }
  for (uint8_t s = k; s < MAX_GRAF; s++) { g[s].per = GRAF_VAZIO; g[s].n = 0; g[s].precisa = false; }
  nG = k;
  return novos;
}
