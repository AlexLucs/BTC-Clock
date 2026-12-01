// Teste da tela Gráfico no PC: g++ -O2 -I.. teste_grafico.cpp ../tela.cpp -o teste_grafico
// Gera PPMs com velas simuladas (passeio aleatório) em vários períodos.
#include "../tela.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <chrono>

struct SaidaImagem : Saida {
  uint16_t img[240 * 240];
  int x0, y, w;
  void inicio(int x, int yy, int ww, int) override { x0 = x; y = yy; w = ww; }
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

static Vela velas[64];

static void simular(int n, uint32_t inicio, uint32_t passo, double p0, double vol, unsigned semente) {
  srand(semente);
  double p = p0;
  for (int i = 0; i < n; i++) {
    double o = p, h = p, l = p;
    for (int k = 0; k < 20; k++) {
      p *= 1 + vol * ((rand() / (double)RAND_MAX) - 0.5);
      if (p > h) h = p;
      if (p < l) l = p;
    }
    velas[i] = {inicio + i * passo, (float)o, (float)h, (float)l, (float)p};
  }
}

int main() {
  static SaidaImagem s;
  struct Caso { const char* nome; int n, nMax; uint32_t passo; const char* rot; bool atraso; };
  Caso casos[] = {
    {"g1h.ppm", 20, 20, 180, "1 H · 3 MIN", false},
    {"g4h.ppm", 16, 16, 900, "4 H · 15 MIN", false},
    {"g6h.ppm", 24, 24, 900, "6 H · 15 MIN", false},
    {"g12h.ppm", 24, 24, 1800, "12 H · 30 MIN", false},
    {"g1d.ppm", 24, 24, 3600, "1 DIA · 1 H", false},
    {"g2h.ppm", 24, 24, 300, "2 H · 5 MIN", false},
    {"g3d.ppm", 18, 18, 14400, "3 DIAS · 4 H", false},
    {"g7d.ppm", 21, 21, 28800, "1 SEMANA · 8 H", false},
    {"gparcial.ppm", 9, 24, 3600, "1 DIA · 1 H", false},
    {"gatraso.ppm", 24, 24, 3600, "1 DIA · 1 H", true},
    {"gvazio.ppm", 0, 24, 3600, "1 DIA · 1 H", false},
  };
  uint32_t agora = 1795456800;   // 23/11/2026 ~ 15:00 (-3)
  for (auto& c : casos) {
    simular(c.n, agora - (c.n - 1) * c.passo - (agora % c.passo), c.passo, 372000, 0.004, 7);
    EstadoGrafico e = {velas, (uint8_t)c.n, (uint8_t)c.nMax, c.passo, c.rot, true,
                       c.n ? velas[c.n - 1].c : 0, c.atraso, 3, -3 * 3600};
    auto t0 = std::chrono::steady_clock::now();
    graficoDesenhar(s, e);
    auto t1 = std::chrono::steady_clock::now();
    char k[96]; graficoChave(e, k, sizeof k);
    fprintf(stderr, "%-14s %.2f ms  chave %s\n", c.nome, std::chrono::duration<double, std::milli>(t1 - t0).count(), k);
    s.gravar(c.nome);
  }
  return 0;
}
