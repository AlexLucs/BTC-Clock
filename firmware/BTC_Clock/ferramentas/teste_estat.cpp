// Teste das estatísticas (estat.h) no PC: g++ -O2 -I.. teste_estat.cpp -o teste_estat
// Compara P50/P95 do histograma com os percentis exatos das mesmas amostras.
#include "../estat.h"
#include <stdio.h>
#include <stdlib.h>
#include <random>
#include <vector>
#include <algorithm>
#include <math.h>

static int falhas = 0;
static int32_t exato(std::vector<int32_t> v, int p) { std::sort(v.begin(), v.end()); size_t k = (v.size() * p + 999) / 1000; if (!k) k = 1; return v[k - 1]; }
static void confere(const char* nome, int32_t est, int32_t ex, double tolRel, int32_t tolAbs) {
  bool ok = fabs((double)est - ex) <= tolAbs + fabs((double)ex) * tolRel;
  printf("  %-34s estimado %8ld  exato %8ld  %s\n", nome, (long)est, (long)ex, ok ? "ok" : "FALHOU");
  if (!ok) falhas++;
}

int main() {
  std::mt19937 r(7);
  { // tensão: linear 10 mV, ruído em torno de 3,31 V e quedas raras
    Estat<71> e(2900, 10); std::vector<int32_t> v; std::normal_distribution<double> g(3310, 8);
    for (int i = 0; i < 50000; i++) { int32_t x = (int32_t)g(r); if (i % 997 == 0) x = 3150; e.add(x); v.push_back(x); }
    printf("tensão (mV)\n"); confere("P50", e.quantil(500), exato(v, 500), 0, 6); confere("P95", e.quantil(950), exato(v, 950), 0, 6);
    confere("mín exato", e.minv, *std::min_element(v.begin(), v.end()), 0, 0); confere("máx exato", e.maxv, *std::max_element(v.begin(), v.end()), 0, 0);
  }
  { // volta do loop: log, bimodal (rápidas ~300 µs, desenhos ~50/190 ms), muitas amostras (divisões)
    Estat<68> e(32, 0); std::vector<int32_t> v; std::lognormal_distribution<double> g(log(300), 0.4);
    for (int i = 0; i < 3000000; i++) { int32_t x = (int32_t)g(r); if (i % 50 == 0) x = 45000 + (int32_t)(r() % 10000); if (i % 400 == 0) x = 190000; e.add(x); v.push_back(x); }
    printf("loop (µs), %lu amostras\n", (unsigned long)e.n); confere("P50", e.quantil(500), exato(v, 500), 0.12, 0); confere("P95", e.quantil(950), exato(v, 950), 0.12, 0);
    confere("P99", e.quantil(990), exato(v, 990), 0.12, 0); confere("P99,9", e.quantil(999), exato(v, 999), 0.12, 0); confere("máx", e.maxv, *std::max_element(v.begin(), v.end()), 0, 0);
  }
  { // handshake (ms): poucas amostras
    Estat<24> e(256, 0); std::vector<int32_t> v; int32_t a[] = {2186, 2172, 1804, 2059, 1950};
    for (int32_t x : a) { e.add(x); v.push_back(x); }
    printf("handshake (ms)\n"); confere("P50", e.quantil(500), exato(v, 500), 0.12, 0); confere("máx", e.maxv, 2186, 0, 0);
  }
  { // sinal (dBm, negativo), linear de 2 dB
    Estat<36> e(-100, 2); std::vector<int32_t> v;
    for (int i = 0; i < 10000; i++) { int32_t x = -46 - (int32_t)(r() % 12); e.add(x); v.push_back(x); }
    printf("sinal (dBm)\n"); confere("P50", e.quantil(500), exato(v, 500), 0, 2); confere("pior", e.minv, -57, 0, 0);
  }
  { // borda: uma amostra e fora das faixas
    Estat<24> e(256, 0); e.add(100); printf("borda\n"); confere("uma amostra abaixo da base", e.quantil(500), 100, 0, 0);
    Estat<24> f(256, 0); f.add(90000000); confere("muito acima", f.quantil(500), 90000000, 0, 0);
    Estat<24> z(256, 0); confere("vazio", z.quantil(500), 0, 0, 0);
  }
  if (falhas) { printf("%d FALHA(S)\n", falhas); return 1; }
  printf("todos os testes passaram\n");
  return 0;
}
