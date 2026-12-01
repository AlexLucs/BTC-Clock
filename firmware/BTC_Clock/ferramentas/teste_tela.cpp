// Teste do desenho no PC: g++ -O2 -I.. teste_tela.cpp ../tela.cpp -o teste_tela
// Gera PPMs 240x240 de vários estados (comparar com o btc_tela.py).
#include "../tela.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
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

int main(int argc, char** argv) {
  // nome preco variacao temDado atrasado minutos [hh:mm:ss] [rótulo da variação, 0.6.5: "VARIAÇÃO 29/11"]
  if (argc < 7) { fprintf(stderr, "uso: nome preco var temDado atrasado min\n"); return 1; }
  static SaidaImagem s;
  EstadoPrincipal e = {};
  e.preco = atof(argv[2]); e.variacao = atof(argv[3]);
  e.temDado = atoi(argv[4]); e.atrasado = atoi(argv[5]); e.minutosAtraso = atoi(argv[6]);
  e.temHora = true;
  e.quando.tm_year = 126; e.quando.tm_mon = 10; e.quando.tm_mday = 21;
  e.quando.tm_hour = 14; e.quando.tm_min = 32; e.quando.tm_sec = 7;
  if (argc > 7) sscanf(argv[7], "%d:%d:%d", &e.quando.tm_hour, &e.quando.tm_min, &e.quando.tm_sec);  // hora opcional
  if (argc > 8) e.rotuloVar = argv[8];
  auto t0 = std::chrono::steady_clock::now();
  principalDesenhar(s, e, REG_TUDO);
  auto t1 = std::chrono::steady_clock::now();
  fprintf(stderr, "%s: %.2f ms\n", argv[1], std::chrono::duration<double, std::milli>(t1 - t0).count());
  s.gravar(argv[1]);
  return 0;
}
