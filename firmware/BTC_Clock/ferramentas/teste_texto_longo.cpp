// 0.8.8: textos longos nas telas de sistema (a tela "Atualização não instalada" mostra o erro inteiro). Até a 0.8.7
// o "..." do corte passava 2 bytes do fim do buffer com 78 bytes ou mais. O AddressSanitizer acusa se voltar.
// Uso: g++ -std=c++17 -g -fsanitize=address -I.. teste_texto_longo.cpp ../tela.cpp -o teste_texto_longo ; ./teste_texto_longo
#include "../tela.h"
#include <stdio.h>
#include <string>

struct SaidaNula : Saida {
  void inicio(int, int, int, int) override {}
  void linha(const uint16_t*, int) override {}
  void fim() override {}
};

int main() {
  static SaidaNula s;
  for (size_t n = 1; n <= 111; n++) {      // ultimoErro e atuErro têm até 111 bytes
    std::string larga(n, 'W'), estreita(n, 'i'), acento;
    while (acento.size() + 2 <= n) acento += "ã";
    for (const std::string& t : {larga, estreita, acento})
      logoDesenhar(s, t.c_str(), t.c_str(), t.c_str(), "0.8.8");
  }
  printf("ok\n");
  return 0;
}
