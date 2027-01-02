// Resposta da página em partes: formato, corte na primeira espera esgotada, prazo total e cortes agrupados no log.
// Uso: py extrair_envio.py ; g++ -std=c++17 -I.. teste_envio.cpp -o teste_envio ; ./teste_envio
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <string>
#define PSTR(s) (s)
#define snprintf_P snprintf
#define DIAG true
#define HTTP_MAX_SEND_WAIT 5000
static uint32_t ms_ = 1000;
static uint32_t millis() { return ms_; }
static uint32_t agoraParede() { return ms_ / 1000; }
static uint32_t desde(uint32_t marca) { uint32_t d = millis() - marca; return d > 0xFFFFFC17UL ? 0 : d; }
static char webRota[28] = "GET /api/status";
static std::string log_;
static void registrarD(const char* f, ...) { char b[200]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); log_ += b; log_ += "\n"; }

// Conexão simulada: na escrita nº "trava" a confirmação demora "demora" ms; além do prazo, a escrita sai incompleta
struct Cliente {
  std::string rx; uint32_t prazo = 5000, demora = 0; int escritas = 0, trava = -1, trava2 = -1; bool aberta = true, abortada = false;
  void setTimeout(uint32_t p) { prazo = p; }
  size_t write(const uint8_t* p, size_t n) {
    int k = escritas++;
    if (!aberta) return 0;
    if (trava >= 0 && (k == trava || k == trava2 || abortado_)) {
      if (demora > prazo) { ms_ += prazo; abortado_ = true; return 0; }
      ms_ += demora;
    }
    rx.append((const char*)p, n); return n;
  }
  bool connected() { return aberta; }
  void abort() { abortada = true; aberta = false; }
  bool abortado_ = false;
};
struct { Cliente c; bool partes = true; Cliente& client() { return c; } bool emPartes() const { return partes; } } server;
#include "_envio.h"

static int falhas = 0;
static void confere(bool c, const char* o) { printf("%s %s\n", c ? "OK    " : "FALHOU", o); if (!c) falhas++; }
static uint32_t responder(Cliente c, bool partes = true) {
  server.c = c; server.partes = partes; webEnvioMs = millis() | 1; webEnvioCortado = false;
  uint32_t t = millis();
  webEnviar("{\"a\":1", 6); webEnviar(",\"b\":22}", 8); webEnviar("", 0);
  return millis() - t;
}
static Cliente lento(int k, uint32_t d, int k2 = -1) { Cliente c; c.trava = k; c.trava2 = k2; c.demora = d; return c; }

int main() {
  responder({});
  confere(server.c.rx == "6\r\n{\"a\":1\r\n8\r\n,\"b\":22}\r\n0\r\n\r\n" && !webEnvioCortado, "HTTP/1.1: partes completas e fim");
  confere(server.c.prazo == HTTP_MAX_SEND_WAIT, "no fim, o prazo do core volta");
  responder({}, false);
  confere(server.c.rx == "{\"a\":1,\"b\":22}", "HTTP/1.0: corpo sem partes");
  std::string longo(320, 'x'); server.c = {}; server.partes = true; webEnvioMs = millis(); webEnvioCortado = false; webEnviar(longo.c_str(), 320);
  confere(server.c.rx == "140\r\n" + longo + "\r\n", "tamanho em hexadecimal");

  responder(lento(1, 1000)); confere(!webEnvioCortado && !webCortesEnvio, "atraso de 1 s: passa");
  for (int k = 0; k < 8; k++) {
    uint32_t antes = webCortesEnvio, t = responder(lento(k, 3000));
    if (t != 1500 || !server.c.abortada || server.c.escritas != k + 1 || webCortesEnvio != antes + 1) { confere(false, "corte na primeira espera"); break; }
    if (k == 7) confere(true, "em qualquer escrita, corta na primeira espera esgotada (1,5 s) e não tenta mais");
  }
  confere(responder(lento(1, 1400, 4)) <= 2001 && webEnvioCortado, "duas esperas de 1,4 s: no máximo 2 s ao todo");
  uint32_t antes = webCortesEnvio; Cliente f; f.aberta = false;
  confere(responder(f) == 0 && webCortesEnvio == antes && server.c.escritas == 1, "fechada pelo navegador: para, sem contar como envio lento");

  log_ = ""; webCorteLogMs = 0; webCortesCalados = 0;
  for (int i = 0; i < 4; i++) { responder(lento(1, 3000)); ms_ += 60000; }
  confere(log_ == "página: envio lento cortado (GET /api/status)\n", "4 cortes em minutos: uma linha");
  log_ = ""; ms_ += 3600000; responder(lento(1, 3000));
  confere(log_ == "página: envio lento cortado (GET /api/status), +3 desde o último aviso\n", "depois de uma hora: a linha com a conta");
  log_ = ""; ms_ += 3600000; responder(lento(1, 3000));
  confere(log_ == "página: envio lento cortado (GET /api/status)\n", "sem outros no meio: sem a conta");
  confere(webCorteT == agoraParede() && webCorteMs, "hora do último corte");
  printf("\n%s (%d falha(s))\n", falhas ? "FALHOU" : "TUDO OK", falhas);
  return falhas != 0;
}
