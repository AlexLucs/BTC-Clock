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

  // --- ordenarGraficos (0.7.7: lista livre; empate na ordem da lista) ---
  {
    uint8_t o[3];
    const uint8_t p1[3] = {2, 4, 1};                                          // 1d, 1h, 6h
    ordenarGraficos(p1, 3, DUR, o);
    CONFERE(o[0] == 1 && o[1] == 2 && o[2] == 0);                             // 1h, 6h, 1d
    const uint8_t p2[3] = {2, 2, 7};                                          // 1d, 1d, 1 semana
    ordenarGraficos(p2, 3, DUR, o);
    CONFERE(o[0] == 0 && o[1] == 1 && o[2] == 2);                             // empate: ordem da lista
    const uint8_t p3[3] = {7, 2, 2};
    ordenarGraficos(p3, 3, DUR, o);
    CONFERE(o[0] == 1 && o[1] == 2 && o[2] == 0);
    for (int a = 0; a < 8; a++) for (int b = 0; b < 8; b++) for (int c = 0; c < 8; c++) {
      const uint8_t p[3] = {(uint8_t)a, (uint8_t)b, (uint8_t)c};
      ordenarGraficos(p, 3, DUR, o);
      for (int i = 1; i < 3; i++) CONFERE(DUR[p[o[i - 1]]] < DUR[p[o[i]]] || (DUR[p[o[i - 1]]] == DUR[p[o[i]]] && o[i - 1] < o[i]));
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

  // --- seqRodizio (0.7.7: até 3 pares na Principal; intercalada = cada par com os gráficos dele) ---
  {
    uint8_t s[MAX_SEQ]; uint8_t n;
    const uint8_t P = PASSO_PRINCIPAL;
    const uint8_t um[1] = {0}, tres[3] = {0, 1, 2};
    const uint8_t gIg[3] = {0, 0, 0}, gDif[3] = {0, 1, 2}, gFora[3] = {1, 0, 0};
    n = seqRodizio(true, true, 1, um, 3, gIg, false, s);                 // um par: igual à 0.6.5
    CONFERE(n == 4 && s[0] == P && s[1] == 0 && s[2] == 1 && s[3] == 2);
    n = seqRodizio(true, true, 1, um, 3, gIg, true, s);
    CONFERE(n == 6 && s[0] == P && s[1] == 0 && s[2] == P && s[3] == 1 && s[4] == P && s[5] == 2);
    n = seqRodizio(true, true, 3, tres, 3, gDif, false, s);              // P1 P2 P3 G1 G2 G3
    CONFERE(n == 6 && s[0] == P && s[1] == (P | 1) && s[2] == (P | 2) && s[3] == 0 && s[4] == 1 && s[5] == 2);
    n = seqRodizio(true, true, 3, tres, 3, gDif, true, s);               // P(BTC) G BTC P(ETH) G ETH P(XRP) G XRP
    CONFERE(n == 6 && s[0] == P && s[1] == 0 && s[2] == (P | 1) && s[3] == 1 && s[4] == (P | 2) && s[5] == 2);
    n = seqRodizio(true, true, 3, tres, 3, gIg, true, s);                // 3 gráficos do 1º par; os outros sem gráfico
    CONFERE(n == 8 && s[0] == P && s[1] == 0 && s[2] == P && s[3] == 1 && s[4] == P && s[5] == 2 && s[6] == (P | 1) && s[7] == (P | 2));
    const uint8_t dois[2] = {0, 2};
    n = seqRodizio(true, true, 2, dois, 3, gFora, true, s);              // gráfico de par fora da Principal: no fim
    CONFERE(n == 7 && s[0] == P && s[1] == 1 && s[2] == P && s[3] == 2 && s[4] == (P | 1) && s[5] == P && s[6] == 0);
    n = seqRodizio(false, true, 3, tres, 2, gDif, true, s);              // sem Principal: só os gráficos
    CONFERE(n == 2 && s[0] == 0 && s[1] == 1);
    n = seqRodizio(true, false, 3, tres, 3, gDif, true, s);              // sem gráficos: os pares da Principal
    CONFERE(n == 3 && s[0] == P && s[1] == (P | 1) && s[2] == (P | 2));
    CONFERE(seqRodizio(false, false, 3, tres, 3, gDif, false, s) == 0);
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

  // --- reordenarGraficos: mantém as velas dos que ficam (mesmo período e mesmo par), em qualquer troca ---
  {
    srand(1);
    auto sortear = [](uint8_t* per, uint8_t* par) {   // 1 a 3 gráficos sem repetir (período, par)
      uint8_t k = 1 + rand() % 3;
      for (uint8_t i = 0; i < k; i++) {
        bool rep;
        do { per[i] = rand() % 8; par[i] = rand() % 3; rep = false; for (uint8_t j = 0; j < i; j++) if (per[j] == per[i] && par[j] == par[i]) rep = true; } while (rep);
      }
      return k;
    };
    for (int rodada = 0; rodada < 20000; rodada++) {
      static Grafico g[MAX_GRAF];
      uint8_t nG = 0;
      uint8_t l1[3], q1[3], ix[3], o1[3], r1[3];
      uint8_t k1 = sortear(l1, q1);
      ordenarGraficos(l1, k1, DUR, ix);
      for (int i = 0; i < k1; i++) { o1[i] = l1[ix[i]]; r1[i] = q1[ix[i]]; }
      uint8_t nov = reordenarGraficos(g, nG, o1, r1, k1);
      CONFERE(nG == k1 && nov == (1u << k1) - 1);
      for (int i = 0; i < k1; i++) { g[i].n = 1 + o1[i]; g[i].precisa = false; g[i].v[0].t = 1000 + o1[i] * 10 + r1[i]; }   // marca
      uint8_t l2[3], q2[3], o2[3], r2[3];
      uint8_t k2 = sortear(l2, q2);
      ordenarGraficos(l2, k2, DUR, ix);
      for (int i = 0; i < k2; i++) { o2[i] = l2[ix[i]]; r2[i] = q2[ix[i]]; }
      nov = reordenarGraficos(g, nG, o2, r2, k2);
      CONFERE(nG == k2);
      for (int i = 0; i < k2; i++) {
        CONFERE(g[i].per == o2[i] && g[i].par == r2[i]);
        bool estava = false; for (int j = 0; j < k1; j++) if (o1[j] == o2[i] && r1[j] == r2[i]) estava = true;
        CONFERE(((nov >> i) & 1) == !estava);
        if (estava) CONFERE(g[i].n == 1 + o2[i] && g[i].v[0].t == 1000u + o2[i] * 10 + r2[i] && !g[i].precisa);
        else CONFERE(g[i].n == 0 && g[i].precisa);
      }
      for (int i = k2; i < MAX_GRAF; i++) CONFERE(g[i].per == GRAF_VAZIO && g[i].n == 0);
    }
  }

  printf(falhas ? "%d FALHA(S)\n" : "teste_graficos: tudo certo\n", falhas);
  return falhas != 0;
}
