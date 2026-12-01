// Teste de graficos.h (0.6.5): vela pelo preço, ordem dos períodos, meia-noite local, rodízio,
// fonte das velas e reordenação mantendo as velas. Uso: g++ -std=c++17 -I.. teste_graficos.cpp && ./a.out
#include <cstdio>
#include <cstdlib>
#include <vector>
#include "../graficos.h"

static int falhas = 0;
#define CONFERE(c) do { if (!(c)) { printf("FALHOU linha %d: %s\n", __LINE__, #c); falhas++; } } while (0)

// Tabela igual à PERIODOS do firmware (posição: id, intervalo, n, seg)
struct P { const char* id; const char* iv; uint8_t n; uint32_t seg; };
static const P PER[] = {{"4h", "15m", 16, 900}, {"6h", "15m", 24, 900}, {"1d", "1h", 24, 3600}, {"3d", "4h", 18, 14400},
                        {"1h", "3m", 20, 180}, {"12h", "30m", 24, 1800}, {"2h", "5m", 24, 300}, {"7d", "8h", 21, 28800}};
static uint32_t DUR[8];

int main() {
  for (int i = 0; i < 8; i++) DUR[i] = PER[i].n * PER[i].seg;

  // --- velaPorPreco ---
  {
    Vela v[4] = {}; uint8_t n = 0;
    CONFERE(!velaPorPreco(v, n, 4, 60, 1000, 10));          // sem histórico: nada
    v[0] = {960, 9, 11, 8, 10}; n = 1;
    CONFERE(velaPorPreco(v, n, 4, 60, 1000, 12));           // mesma vela: máxima
    CONFERE(n == 1 && v[0].h == 12 && v[0].c == 12 && v[0].l == 8 && v[0].o == 9);
    velaPorPreco(v, n, 4, 60, 1010, 7);
    CONFERE(v[0].l == 7 && v[0].c == 7 && v[0].h == 12);
    CONFERE(!velaPorPreco(v, n, 4, 60, 1010, 7));           // igual: não mudou
    CONFERE(!velaPorPreco(v, n, 4, 60, 900, 50));           // antes da última vela: ignora
    velaPorPreco(v, n, 4, 60, 1020, 8);                     // vela nova (1020 = início)
    CONFERE(n == 2 && v[1].t == 1020 && v[1].o == 8 && v[1].h == 8 && v[1].l == 8);
    velaPorPreco(v, n, 4, 60, 1300, 9);                     // pula 4 intervalos sem negócio
    CONFERE(n == 3 && v[2].t == 1260);
    velaPorPreco(v, n, 4, 60, 1320, 9); velaPorPreco(v, n, 4, 60, 1380, 9);   // enche e rola
    CONFERE(n == 4 && v[0].t == 1020 && v[3].t == 1380);
    CONFERE(!velaPorPreco(v, n, 4, 60, 1400, 0));           // preço inválido
  }

  // --- ordenarPeriodos ---
  {
    uint8_t o[3];
    uint8_t k = ordenarPeriodos((1 << 2) | (1 << 4) | (1 << 1), DUR, 8, o);   // 1d, 1h, 6h
    CONFERE(k == 3 && o[0] == 4 && o[1] == 1 && o[2] == 2);                   // 1h, 6h, 1d
    k = ordenarPeriodos(0xFF, DUR, 8, o);                                     // todos: os 3 mais curtos
    CONFERE(k == 3 && o[0] == 4 && o[1] == 6 && o[2] == 0);                   // 1h, 2h, 4h
    k = ordenarPeriodos(1 << 7, DUR, 8, o);
    CONFERE(k == 1 && o[0] == 7);
    CONFERE(ordenarPeriodos(0, DUR, 8, o) == 0);
    // todas as combinações de 1 a 3: ordem crescente e os mesmos períodos
    for (int m = 1; m < 256; m++) {
      if (contarBits(m) > 3) continue;
      k = ordenarPeriodos(m, DUR, 8, o);
      CONFERE(k == contarBits(m));
      for (int i = 0; i < k; i++) CONFERE(m & (1 << o[i]));
      for (int i = 1; i < k; i++) CONFERE(DUR[o[i - 1]] <= DUR[o[i]]);
    }
  }

  // --- meiaNoiteLocal (Brasília, -3 h) ---
  {
    // 29/11/2026 00:00:00 -03 = 29/11/2026 03:00:00 UTC = 1795921200
    const uint32_t m = 1795921200;
    CONFERE(meiaNoiteLocal(m, -10800) == m);
    CONFERE(meiaNoiteLocal(m + 1, -10800) == m);
    CONFERE(meiaNoiteLocal(m + 86399, -10800) == m);
    CONFERE(meiaNoiteLocal(m - 1, -10800) == m - 86400);
    CONFERE(meiaNoiteLocal(m - 3 * 3600, -10800) == m - 86400);   // 00:00 UTC = 21:00 do dia anterior
    CONFERE((m % 3600) == 0);                                     // começa uma vela de 1 h da Binance
  }

  // --- seqRodizio ---
  {
    uint8_t s[6]; uint8_t n;
    n = seqRodizio(true, true, 3, false, s);
    CONFERE(n == 4 && s[0] == PASSO_PRINCIPAL && s[1] == 0 && s[2] == 1 && s[3] == 2);
    n = seqRodizio(true, true, 3, true, s);
    CONFERE(n == 6 && s[0] == PASSO_PRINCIPAL && s[1] == 0 && s[2] == PASSO_PRINCIPAL && s[3] == 1 && s[4] == PASSO_PRINCIPAL && s[5] == 2);
    n = seqRodizio(true, true, 1, true, s);
    CONFERE(n == 2 && s[0] == PASSO_PRINCIPAL && s[1] == 0);   // com 1 gráfico, igual nas duas opções
    n = seqRodizio(true, true, 1, false, s);
    CONFERE(n == 2 && s[0] == PASSO_PRINCIPAL && s[1] == 0);
    n = seqRodizio(false, true, 2, true, s);
    CONFERE(n == 2 && s[0] == 0 && s[1] == 1);                // sem Principal: só os gráficos
    n = seqRodizio(true, false, 3, true, s);
    CONFERE(n == 1 && s[0] == PASSO_PRINCIPAL);
    CONFERE(seqRodizio(false, false, 3, false, s) == 0);
  }

  // --- fonteVelas / copiarUltimas ---
  {
    const char* iv[3] = {"15m", "15m", "1h"};   // 4h, 6h, 1d
    uint8_t n[3] = {16, 24, 24};
    CONFERE(fonteVelas(0, 3, iv, n) == 1);      // 4 h vem do 6 h
    CONFERE(fonteVelas(1, 3, iv, n) == -1);
    CONFERE(fonteVelas(2, 3, iv, n) == -1);
    const char* iv2[2] = {"1h", "1h"}; uint8_t n2[2] = {24, 24};
    CONFERE(fonteVelas(0, 2, iv2, n2) == -1 && fonteVelas(1, 2, iv2, n2) == 0);   // empate: o de posição menor
    Vela src[24], dst[24];
    for (int i = 0; i < 24; i++) src[i] = {(uint32_t)(i * 900), 1, 2, 0, 1};
    CONFERE(copiarUltimas(dst, 16, src, 24) == 16 && dst[0].t == 8 * 900 && dst[15].t == 23 * 900);
    CONFERE(copiarUltimas(dst, 16, src, 5) == 5 && dst[0].t == 0);
  }

  // --- reordenarGraficos: mantém as velas dos que ficam, em qualquer troca ---
  {
    srand(1);
    for (int rodada = 0; rodada < 20000; rodada++) {
      static Grafico g[MAX_GRAF];
      uint8_t nG = 0;
      int m1 = 0; while (!m1 || contarBits(m1) > 3) m1 = rand() & 0xFF;
      uint8_t o1[3]; uint8_t k1 = ordenarPeriodos(m1, DUR, 8, o1);
      uint8_t nov = reordenarGraficos(g, nG, o1, k1);
      CONFERE(nG == k1 && nov == (1u << k1) - 1);
      for (int i = 0; i < k1; i++) { g[i].n = 1 + o1[i]; g[i].precisa = false; g[i].v[0].t = 1000 + o1[i]; }   // marca
      int m2 = 0; while (!m2 || contarBits(m2) > 3) m2 = rand() & 0xFF;
      uint8_t o2[3]; uint8_t k2 = ordenarPeriodos(m2, DUR, 8, o2);
      nov = reordenarGraficos(g, nG, o2, k2);
      CONFERE(nG == k2);
      for (int i = 0; i < k2; i++) {
        CONFERE(g[i].per == o2[i]);
        bool estava = m1 & (1 << o2[i]);
        CONFERE(((nov >> i) & 1) == !estava);
        if (estava) CONFERE(g[i].n == 1 + o2[i] && g[i].v[0].t == 1000u + o2[i] && !g[i].precisa);
        else CONFERE(g[i].n == 0 && g[i].precisa);
      }
      for (int i = k2; i < MAX_GRAF; i++) CONFERE(g[i].per == GRAF_VAZIO && g[i].n == 0);
    }
  }

  printf(falhas ? "%d FALHA(S)\n" : "teste_graficos: tudo certo\n", falhas);
  return falhas != 0;
}
