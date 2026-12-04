// 0.7.6: pares da Binance (pares.h) e telas com outros pares.
// g++ -O2 -I.. teste_pares.cpp ../tela.cpp -o teste_pares && ./teste_pares   (grava par_*.ppm)
#include "../pares.h"
#include "../tela.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

static int falhas = 0;
#define CONFERE(c) do { if (!(c)) { printf("FALHOU %s:%d: %s\n", __FILE__, __LINE__, #c); falhas++; } } while (0)

struct SaidaImagem : Saida {
  uint16_t img[240 * 240];
  int x0, y;
  void inicio(int x, int yy, int, int) override { x0 = x; y = yy; }
  void linha(const uint16_t* px, int n) override { memcpy(&img[y * 240 + x0], px, n * 2); y++; }
  void fim() override {}
  void gravar(const char* nome) {
    FILE* f = fopen(nome, "wb");
    fprintf(f, "P6 240 240 255\n");
    for (int i = 0; i < 240 * 240; i++) {
      uint16_t c = img[i];
      unsigned char rgb[3] = {(unsigned char)((c >> 8) & 0xF8), (unsigned char)((c >> 3) & 0xFC), (unsigned char)((c << 3) & 0xF8)};
      fwrite(rgb, 1, 3, f);
    }
    fclose(f);
  }
};

static void testesUnitarios() {
  char s[TAM_SIMBOLO];
  CONFERE(normalizarSimbolo("ethbrl", s) && !strcmp(s, "ETHBRL"));
  CONFERE(normalizarSimbolo("1000SATSFDUSD", s));
  CONFERE(!normalizarSimbolo("BTC", s));                    // curto demais
  CONFERE(!normalizarSimbolo("BTC/BRL", s));                // barra
  CONFERE(!normalizarSimbolo("BTCBRL\"x", s));
  CONFERE(!normalizarSimbolo("ABCDEFGHIJKLMNOP", s));       // 16: não cabe

  InfoPar i;
  infoPar("BTCBRL", i);  CONFERE(!strcmp(i.rotulo, "BTC/BRL") && !strcmp(i.prefixo, "R$") && i.inicial == 'B');
  infoPar("BTCUSDT", i); CONFERE(!strcmp(i.rotulo, "BTC/USDT") && !strcmp(i.prefixo, "US$"));
  infoPar("ETHFDUSD", i); CONFERE(!strcmp(i.rotulo, "ETH/FDUSD") && !strcmp(i.prefixo, "US$"));
  infoPar("XRPBRL", i);  CONFERE(!strcmp(i.rotulo, "XRP/BRL") && i.inicial == 'X');
  infoPar("ETHBTC", i);  CONFERE(!strcmp(i.rotulo, "ETH/BTC") && !strcmp(i.prefixo, ""));
  infoPar("BTCEUR", i);  CONFERE(!strcmp(i.rotulo, "BTC/EUR") && !strcmp(i.prefixo, "€"));
  infoPar("ABCXYZ", i);  CONFERE(!strcmp(i.rotulo, "ABCXYZ") && !strcmp(i.prefixo, ""));

  CONFERE(casasPreco(512345) == 0 && casasPreco(10000) == 0 && casasPreco(9999.9) == 2);
  CONFERE(casasPreco(3123.4) == 2 && casasPreco(12.3) == 3 && casasPreco(1.5) == 4 && casasPreco(150) == 2);
  CONFERE(casasPreco(0.123) == 5 && casasPreco(0.0000123) == 6 && casasPreco(0) == 0);

  char b[32];
  precoBR(512345.4, 0, b, sizeof b); CONFERE(!strcmp(b, "512.345"));
  precoBR(3123.44, 1, b, sizeof b);  CONFERE(!strcmp(b, "3.123,4"));
  precoBR(12.3456, 3, b, sizeof b);  CONFERE(!strcmp(b, "12,346"));
  precoBR(0.000123, 6, b, sizeof b); CONFERE(!strcmp(b, "0,000123"));
  precoBR(0.9999996, 6, b, sizeof b); CONFERE(!strcmp(b, "1,000000"));

  char sims[MAX_PARES][TAM_SIMBOLO] = {"BTCBRL", "ETHBRL", "1000SATSFDUSD"};
  char cam[200];
  CONFERE(caminhoStreams(sims, 3, cam, sizeof cam) &&
          !strcmp(cam, "btcbrl@miniTicker/ethbrl@miniTicker/1000satsfdusd@miniTicker"));
  CONFERE(caminhoStreams(sims, 3, cam, 20) == 0);
  CONFERE(parDaMensagem("{\"stream\":\"ethbrl@miniTicker\",\"data\":{\"e\":\"24hrMiniTicker\",\"s\":\"ETHBRL\"}}", sims, 3) == 1);
  CONFERE(parDaMensagem("{\"s\":\"ETHBRLX\"}", sims, 3) == -1);
  CONFERE(parDaMensagem("{\"e\":\"24hrMiniTicker\"}", sims, 1) == 0);
  CONFERE(parDaMensagem("{\"e\":\"24hrMiniTicker\"}", sims, 3) == -1);

  // atribuição: Principal (0) + 8 períodos (1..8); limite de 3 pares diferentes nas telas em uso
  char t[MAX_PARES][TAM_SIMBOLO] = {"BTCBRL", "", ""};
  uint8_t idx[9] = {0};
  bool usada[9] = {true, false, false, false, false, false, true, false, false};   // Principal + 1 dia
  usada[3] = true; usada[4] = true;                                                    // + 4 h e 6 h
  CONFERE(atribuirPar(t, idx, usada, 9, 6, "XRPBRL") && idx[6] == 1 && !strcmp(t[1], "XRPBRL"));
  CONFERE(atribuirPar(t, idx, usada, 9, 3, "ETHBRL") && idx[3] == 2);
  CONFERE(!atribuirPar(t, idx, usada, 9, 4, "BTCUSDT"));                              // 4º par: recusado
  CONFERE(atribuirPar(t, idx, usada, 9, 4, "ETHBRL") && idx[4] == 2);                // igual: reaproveita
  CONFERE(atribuirPar(t, idx, usada, 9, 6, "BTCUSDT") && idx[6] == 1);               // XRP saiu: posição livre
  usada[3] = usada[4] = false;                                                         // ETH fora de uso
  CONFERE(atribuirPar(t, idx, usada, 9, 0, "SOLBRL") && idx[0] != 1);
}

static void telas() {
  static SaidaImagem s;
  struct { const char* sim; double preco, var; } P[] = {
    {"BTCBRL", 512345, -0.87}, {"BTCUSDT", 97123.45, 1.23}, {"ETHBRL", 18234.5, 2.5}, {"XRPBRL", 12.3456, -4.2},
    {"ETHUSDT", 3123.44, 0.12}, {"1000SATSFDUSD", 0.0001234, 10.5}, {"BTCBRL", 1234567, 0.5},
  };
  for (auto& p : P) {
    InfoPar i; infoPar(p.sim, i);
    EstadoPrincipal e = {};
    e.temDado = true; e.preco = p.preco; e.variacao = p.var; e.temHora = true;
    e.quando.tm_year = 126; e.quando.tm_mon = 11; e.quando.tm_mday = 3; e.quando.tm_hour = 19; e.quando.tm_min = 16;
    e.par = i.rotulo; e.prefixo = i.prefixo; e.inicial = i.inicial; e.casas = casasPreco(p.preco);
    principalDesenhar(s, e, REG_TUDO);
    char nome[64]; snprintf(nome, sizeof nome, "par_p_%s%s.ppm", p.sim, p.preco > 1e6 ? "_7dig" : "");
    s.gravar(nome);

    static Vela v[24];
    for (int k = 0; k < 24; k++) {
      double base = p.preco * (1 + 0.02 * sin(k / 3.0)), d = p.preco * 0.006;
      v[k] = {1764720000u + k * 3600u, (float)base, (float)(base + d), (float)(base - d), (float)(base + d * cos(k))};
    }
    EstadoGrafico g = {};
    g.velas = v; g.n = 24; g.nMax = 24; g.intervaloS = 3600; g.rotulo = "1 SEMANA · 8 H";
    g.temDado = true; g.preco = p.preco; g.fusoS = -10800;
    bool btc = !strcmp(p.sim, "BTCBRL");
    g.par = btc ? nullptr : i.rotulo; g.prefixo = i.prefixo; g.inicial = i.inicial; g.casas = casasPreco(p.preco);
    graficoDesenhar(s, g);
    snprintf(nome, sizeof nome, "par_g_%s%s.ppm", p.sim, p.preco > 1e6 ? "_7dig" : "");
    s.gravar(nome);
  }
}

int main() {
  testesUnitarios();
  telas();
  printf(falhas ? "%d falha(s)\n" : "pares: ok\n", falhas);
  return falhas != 0;
}
