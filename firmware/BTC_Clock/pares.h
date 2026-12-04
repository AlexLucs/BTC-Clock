// 0.7.6: pares da Binance (até MAX_PARES diferentes ao mesmo tempo, um por tela).
// Sem Arduino (testado no PC: ferramentas/teste_pares.cpp).
#pragma once
#include <stdint.h>
#include <string.h>
#include <math.h>
#ifdef ARDUINO
#include <pgmspace.h>
#else
#ifndef PROGMEM
#define PROGMEM
#endif
#define memcpy_P memcpy
#endif

#define MAX_PARES 3
#define TAM_SIMBOLO 16              // "1000SATSFDUSD" e afins cabem (15 caracteres + 0)
#define SIMBOLO_PADRAO "BTCBRL"

// Símbolo da Binance: 5 a 15 letras maiúsculas ou dígitos. Converte para maiúsculas; false = inválido.
static inline bool normalizarSimbolo(const char* in, char* out) {
  size_t n = 0;
  for (; in[n]; n++) {
    char c = in[n];
    if (c >= 'a' && c <= 'z') c = (char)(c - 32);
    if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) || n >= TAM_SIMBOLO - 1) return false;
    out[n] = c;
  }
  out[n] = 0;
  return n >= 5;
}

// Moeda da cotação pelo final do símbolo (a mais longa primeiro) e o prefixo do preço na tela.
// 0.7.7: tabela na flash (textos dentro da estrutura); leitura por memcpy_P
struct Cotacao { char sufixo[6]; char prefixo[5]; };
static const Cotacao COTACOES[] PROGMEM = {
  {"FDUSD", "US$"}, {"USDT", "US$"}, {"USDC", "US$"}, {"BRL", "R$"}, {"EUR", "€"}, {"USD", "US$"},
  {"BTC", ""}, {"ETH", ""}, {"BNB", ""}, {"TRY", ""},
};

struct InfoPar {                    // valores iniciais: nunca um ponteiro nulo antes do infoPar()
  char rotulo[TAM_SIMBOLO + 1] = "BTC/BRL";   // "ETH/BRL" (ou o símbolo inteiro, se a cotação não for conhecida)
  char prefixo[5] = "R$";           // "R$", "US$", "€" ou "" (0.7.7: cópia, a tabela está na flash)
  char inicial = 'B';               // letra do logo (moeda base)
};

static inline void infoPar(const char* sim, InfoPar& i) {
  size_t n = strlen(sim);
  i.prefixo[0] = 0;
  i.inicial = sim[0] ? sim[0] : 'B';
  strncpy(i.rotulo, sim, sizeof i.rotulo - 1); i.rotulo[sizeof i.rotulo - 1] = 0;
  for (const Cotacao& cf : COTACOES) {
    Cotacao c; memcpy_P(&c, &cf, sizeof c);
    size_t k = strlen(c.sufixo);
    if (n > k + 1 && !strcmp(sim + n - k, c.sufixo)) {
      memcpy(i.rotulo, sim, n - k);
      i.rotulo[n - k] = '/';
      strcpy(i.rotulo + n - k + 1, c.sufixo);
      memcpy(i.prefixo, c.prefixo, sizeof i.prefixo);
      return;
    }
  }
}

// Casas decimais do preço: ~5 algarismos significativos, no mínimo 2 e no máximo 6 casas (0.7.7: mínimo
// 2, Leon). 10.000 ou mais: nenhuma (o BTC/BRL fica como sempre foi). Ex.: 3.123,44 · 12,345 · 0,12345.
static inline uint8_t casasPreco(double p) {
  if (!(p > 0) || p >= 10000) return 0;
  int e = (int)floor(log10(p));
  int c = 4 - e;
  return (uint8_t)(c < 2 ? 2 : c > 6 ? 6 : c);
}

// Caminho do stream combinado: "btcbrl@miniTicker/ethbrl@miniTicker". Devolve o tamanho (0 = não coube).
static inline size_t caminhoStreams(const char sims[][TAM_SIMBOLO], uint8_t n, char* out, size_t cap) {
  size_t o = 0;
  for (uint8_t i = 0; i < n; i++) {
    if (i) { if (o + 1 >= cap) return 0; out[o++] = '/'; }
    for (const char* p = sims[i]; *p; p++) {
      if (o + 1 >= cap) return 0;
      out[o++] = (*p >= 'A' && *p <= 'Z') ? (char)(*p + 32) : *p;
    }
    const char* m = "@miniTicker";
    if (o + strlen(m) + 1 > cap) return 0;
    strcpy(out + o, m); o += strlen(m);
  }
  out[o] = 0;
  return o;
}

// Índice do par de uma mensagem do stream pelo campo "s" ("s":"ETHBRL"); -1 = nenhum dos pares.
static inline int8_t parDaMensagem(const char* msg, const char sims[][TAM_SIMBOLO], uint8_t n) {
  const char* p = strstr(msg, "\"s\":\"");
  if (!p) return n == 1 ? 0 : -1;          // sem o campo: só vale com um par (stream simples)
  p += 5;
  for (uint8_t i = 0; i < n; i++) {
    size_t k = strlen(sims[i]);
    if (!strncmp(p, sims[i], k) && p[k] == '"') return (int8_t)i;
  }
  return -1;
}

// Atribuição dos pares às telas. Cada tela (0 = Principal, 1 + posição em PERIODOS = gráfico daquele
// período) aponta para uma das MAX_PARES posições da tabela. Só a Principal e os períodos marcados
// contam; um período desmarcado volta ao par da Principal.
// Troca o par de uma tela por "sim": reaproveita a posição de um igual ou usa uma livre (sem uso pelas
// outras telas em uso). false = já há MAX_PARES pares diferentes nas outras telas.
// sims: tabela (posição vazia = livre); idx: índice de cada tela; usada: telas que contam.
static inline bool atribuirPar(char sims[][TAM_SIMBOLO], uint8_t* idx, const bool* usada, uint8_t nTelas,
                               uint8_t tela, const char* sim) {
  bool emUso[MAX_PARES] = {false, false, false};
  for (uint8_t t = 0; t < nTelas; t++) if (t != tela && usada[t] && idx[t] < MAX_PARES) emUso[idx[t]] = true;
  for (uint8_t i = 0; i < MAX_PARES; i++)
    if (sims[i][0] && !strcmp(sims[i], sim)) { idx[tela] = i; return true; }
  for (uint8_t i = 0; i < MAX_PARES; i++)
    if (!emUso[i]) {
      strncpy(sims[i], sim, TAM_SIMBOLO - 1); sims[i][TAM_SIMBOLO - 1] = 0;
      idx[tela] = i;
      return true;
    }
  return false;
}
