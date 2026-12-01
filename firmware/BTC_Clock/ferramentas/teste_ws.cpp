// Teste do leitor/montador WebSocket no PC: g++ -O2 -I.. teste_ws.cpp ../ws.cpp -o teste_ws
#include "../ws.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <string>
#include <vector>

struct Q { int op; bool fin; std::string d; bool cortado; };
static std::vector<Q> recebidos;
static void cb(uint8_t op, bool fin, const char* d, uint16_t n, bool c, void*) { recebidos.push_back({op, fin, std::string(d, n), c}); }

static std::vector<uint8_t> quadroServidor(int op, const std::string& s) {
  std::vector<uint8_t> v; v.push_back(0x80 | op);
  if (s.size() < 126) v.push_back(s.size());
  else if (s.size() < 65536) { v.push_back(126); v.push_back(s.size() >> 8); v.push_back(s.size() & 255); }
  else { v.push_back(127); for (int i = 7; i >= 0; i--) v.push_back((uint64_t)s.size() >> (8 * i)); }
  v.insert(v.end(), s.begin(), s.end());
  return v;
}

static int falhas = 0;
#define CONFERE(c, msg) do { if (!(c)) { printf("FALHOU: %s\n", msg); falhas++; } } while (0)

int main() {
  std::string mini = "{\"e\":\"24hrMiniTicker\",\"E\":1795456815721,\"s\":\"BTCBRL\",\"c\":\"370562.00\",\"o\":\"373210.00\",\"h\":\"375000.00\",\"l\":\"369000.00\",\"v\":\"12.3\",\"q\":\"4560000.0\"}";
  std::string grande(300, 'x'), enorme(1000, 'y');
  std::vector<uint8_t> fluxo;
  auto add = [&](std::vector<uint8_t> q) { fluxo.insert(fluxo.end(), q.begin(), q.end()); };
  add(quadroServidor(WS_TEXTO, mini));
  add(quadroServidor(WS_PING, "1795456815721"));
  add(quadroServidor(WS_TEXTO, "{\"result\":[\"btcbrl@miniTicker\"],\"id\":3}"));
  add(quadroServidor(WS_TEXTO, grande));
  add(quadroServidor(WS_TEXTO, enorme));
  add(quadroServidor(WS_PING, ""));
  add(quadroServidor(WS_CLOSE, "\x03\xe8"));

  for (int modo = 0; modo < 3; modo++) {     // tudo de uma vez, byte a byte, pedaços aleatórios
    recebidos.clear();
    WsLeitor L; L.aoQuadro = cb; L.reiniciar();
    srand(42 + modo);
    size_t i = 0;
    while (i < fluxo.size()) {
      size_t k = modo == 0 ? fluxo.size() : modo == 1 ? 1 : 1 + rand() % 37;
      if (i + k > fluxo.size()) k = fluxo.size() - i;
      L.alimentar(&fluxo[i], k); i += k;
    }
    CONFERE(recebidos.size() == 7, "7 quadros");
    if (recebidos.size() != 7) continue;
    CONFERE(recebidos[0].op == WS_TEXTO && recebidos[0].d == mini && !recebidos[0].cortado, "miniTicker");
    CONFERE(recebidos[1].op == WS_PING && recebidos[1].d == "1795456815721", "ping com carga");
    CONFERE(recebidos[2].d.find("\"result\"") != std::string::npos, "resposta de controle");
    CONFERE(recebidos[3].d == grande && !recebidos[3].cortado, "300 B (tamanho de 16 bits)");
    CONFERE(recebidos[4].cortado && recebidos[4].d.size() == WS_MAX_CARGA, "1000 B cortado");
    CONFERE(recebidos[5].op == WS_PING && recebidos[5].d.empty(), "ping vazio");
    CONFERE(recebidos[6].op == WS_CLOSE, "close");
  }

  // quadro de cliente: o próprio leitor desmascara
  uint8_t out[700];
  const char* pedido = "{\"method\":\"LIST_SUBSCRIPTIONS\",\"id\":7}";
  size_t n = wsMontar(out, sizeof out, WS_TEXTO, (const uint8_t*)pedido, strlen(pedido), 0xA1B2C3D4);
  CONFERE(n == 6 + strlen(pedido) && (out[1] & 0x80), "montar mascarado");
  recebidos.clear(); WsLeitor L2; L2.aoQuadro = cb; L2.reiniciar(); L2.alimentar(out, n);
  CONFERE(recebidos.size() == 1 && recebidos[0].d == pedido, "ida e volta com máscara");
  n = wsMontar(out, sizeof out, WS_PONG, (const uint8_t*)grande.data(), 300, 0x01020304);
  recebidos.clear(); L2.reiniciar(); L2.alimentar(out, n);
  CONFERE(recebidos.size() == 1 && recebidos[0].d == grande && recebidos[0].op == WS_PONG, "pong de 300 B");

  char b64[32];
  wsBase64((const uint8_t*)"the sample nonce", 16, b64);
  CONFERE(strcmp(b64, "dGhlIHNhbXBsZSBub25jZQ==") == 0, "base64 (exemplo da RFC 6455)");

  printf(falhas ? "%d falha(s)\n" : "todos os testes passaram\n", falhas);
  return falhas != 0;
}
