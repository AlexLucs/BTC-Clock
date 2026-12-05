// Teste (código extraído do BTC_Clock.ino por extrair_dia.py) da variação no dia e da vela pelo preço
// (0.6.5): partida, virada do dia com o stream contínuo, relógio adiantado em relação à Binance, sem
// cotação 60 s depois da meia-noite, WebSocket fora na virada, buraco antes da meia-noite, abertura
// pelas velas carregadas e liga/desliga da opção no meio do dia.
// Uso: py extrair_dia.py ; g++ -std=c++17 -I.. teste_dia.cpp ../tela.cpp -o teste_dia ; ./teste_dia
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdarg>
#include <cmath>
#include <ctime>
#include <string>
#include <vector>

// --- relógio simulado ---
static uint32_t msAgora = 1000;
static uint32_t paredeAgora = 0;           // s desde 1970 (0 = sem NTP)
static uint32_t millis() { return msAgora; }
static time_t relogio(time_t*) { return paredeAgora; }
#define time(x) relogio(x)
static uint32_t desde(uint32_t marca) { uint32_t d = millis() - marca; return d > 0xFFFFFC17UL ? 0 : d; }
static uint32_t agoraParede() { return paredeAgora > 1700000000 ? paredeAgora : 0; }

// --- o que as funções extraídas usam ---
#define PSTR(x) x
static std::vector<std::string> logs;
#define registrar(f, ...) registrarP(f, ##__VA_ARGS__)
#define registrarD registrar                 // 0.7.9: no teste, como no desenvolvimento
static void registrarP(const char* fmt, ...) {
  char b[200]; va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
  logs.push_back(b);
}
static void milhar(long long v, char* out, size_t n) { snprintf(out, n, "%lld", v); }
static void duracao(uint32_t s, char* out, size_t n) { snprintf(out, n, "%u s", s); }
#include "../graficos.h"
#include "../pares.h"                 // 0.7.6
#include "../tela.h"                  // precoBR (tela.cpp)
#define MAX_VELAS MAX_VELAS_GRAF
#define FUSO_S (-3 * 3600)
static Grafico graf[MAX_GRAF];
static uint8_t nGraf = 0;
static bool ligaGrafico = true, varDia = false, wsAberto = true, temDado = false;
static uint32_t velasPeloPreco = 0, falhasSeguidas = 0, falhaDesdeMs = 0, ultimoOkMs = 0, proximoHistMs = 0;
static uint8_t histFalhasSeguidas = 0;
enum : uint8_t { AB_NENHUMA, AB_STREAM, AB_VELAS, AB_HISTORICO };
static uint32_t aberturaDiaT = 0, aberturaPedidos = 0, aberturaFalhas = 0;
static void confirmar() { ultimoOkMs = millis(); }
#define PROGMEM
#define memcpy_P memcpy
#define WS_SONDA_MS 20000
#define WS_SONDA_MAX_MS 60000
#define WS_SONDA_SOBE_MS 10000
#define WS_SONDA_DESCE_MS 2000
#include "_dia.h"
// 0.7.7: a abertura é por par; o teste usa o par 0 (o da Principal)
#define aberturaDia          parCot[0].ab.v
#define aberturaOrigem       parCot[0].ab.origem
#define aberturaEsperaStream parCot[0].ab.espera
#define precisaAbertura      parCot[0].ab.precisa
#define ultimoTickerT        parCot[0].ab.tickerT

static int falhas = 0;
#define CONFERE(c) do { if (!(c)) { printf("FALHOU linha %d: %s\n", __LINE__, #c); falhas++; } } while (0)

static const uint32_t M29 = 1795921200;     // 29/11/2026 00:00:00 em Brasília (03:00 UTC)

static void zerar() {
  aberturaDia = 0; aberturaDiaT = 0; aberturaOrigem = AB_NENHUMA; aberturaEsperaStream = precisaAbertura = false;
  ultimoTickerT = 0; varDia = true; wsAberto = true; ligaGrafico = true; temDado = false; logs.clear();
  memset(graf, 0, sizeof graf); nGraf = 0;
  for (auto& p : parCot) p = ParCot();
  atualizarInfoPares();
}
// avança o relógio (parede e millis juntos) e roda o loop: conferirDia
static void passar(uint32_t s) { paredeAgora += s; msAgora += s * 1000; conferirDia(); }
static void cotacao(double p, uint32_t tE) { novaCotacao(0, p, p * 0.99, tE); }   // 0.7.6: par 0 (Principal)

int main() {
  setenv("TZ", "<-03>3", 1); tzset();

  // 1) partida às 10:00 com a variação no dia: busca a abertura (sem cotação antes)
  zerar(); paredeAgora = M29 + 10 * 3600; conferirDia();
  CONFERE(aberturaDiaT == M29 && precisaAbertura && !aberturaEsperaStream);
  // 1b) a mesma partida com a opção desligada: nada a buscar
  zerar(); varDia = false; paredeAgora = M29 + 10 * 3600; conferirDia();
  CONFERE(aberturaDiaT == M29 && !precisaAbertura);

  // 2) virada com o stream contínuo: a 1ª cotação do dia novo é a abertura
  zerar(); paredeAgora = M29 - 5; conferirDia();      // dia 28, buscando (partida)
  aberturaDia = 300000; aberturaOrigem = AB_HISTORICO; precisaAbertura = false;
  for (int i = 0; i < 5; i++) { cotacao(300000 + i, paredeAgora); passar(1); }   // até 23:59:59 e vira
  CONFERE(paredeAgora == M29 && aberturaDiaT == M29 && aberturaEsperaStream && aberturaDia == 0);
  cotacao(301234, M29);                                // E = 00:00:00
  CONFERE(aberturaDia == 301234 && aberturaOrigem == AB_STREAM && !aberturaEsperaStream && !precisaAbertura);
  cotacao(305000, M29 + 1);
  CONFERE(aberturaDia == 301234);                      // a abertura não muda mais
  int nLog = 0; for (auto& l : logs) if (strstr(l.c_str(), "abertura do dia 29/11 (BTC/BRL): R$ 301.234")) nLog++;
  CONFERE(nLog == 1);

  // 3) relógio do relógio adiantado: virou aqui, mas a cotação ainda é de 23:59:59 na Binance
  zerar(); paredeAgora = M29 - 2; conferirDia(); precisaAbertura = false;
  cotacao(1, M29 - 2); passar(2);                      // relógio: 00:00:00
  CONFERE(aberturaEsperaStream);
  cotacao(2, M29 - 1);                                 // E de antes da meia-noite: não vale
  CONFERE(aberturaDia == 0 && aberturaEsperaStream);
  cotacao(3, M29);
  CONFERE(aberturaDia == 3 && aberturaOrigem == AB_STREAM);

  // 4) nenhuma cotação em 60 s depois da meia-noite: busca
  zerar(); paredeAgora = M29 - 1; conferirDia(); precisaAbertura = false;
  cotacao(1, M29 - 1); passar(1);
  CONFERE(aberturaEsperaStream);
  for (int i = 0; i < 60; i++) passar(1);
  CONFERE(aberturaEsperaStream);                       // 60 s ainda espera
  passar(1);
  CONFERE(!aberturaEsperaStream && precisaAbertura);

  // 5) WebSocket fora na virada: busca na hora
  zerar(); paredeAgora = M29 - 1; conferirDia(); precisaAbertura = false;
  cotacao(1, M29 - 1); wsAberto = false; passar(1);
  CONFERE(!aberturaEsperaStream && precisaAbertura);

  // 6) buraco antes da meia-noite (última cotação 60 s antes): busca
  zerar(); paredeAgora = M29 - 60; conferirDia(); precisaAbertura = false;
  cotacao(1, M29 - 60); passar(60);
  CONFERE(!aberturaEsperaStream && precisaAbertura);

  // 7) abertura pelas velas carregadas (1 dia = velas de 1 h; uma começa às 00:00)
  zerar(); nGraf = 1; graf[0].per = 2; graf[0].n = 24; graf[0].precisa = false;   // "1d"
  for (int i = 0; i < 24; i++) graf[0].v[i] = Vela{M29 - 14 * 3600 + (uint32_t)i * 3600, 100.0f + i, 0, 0, 0};
  paredeAgora = M29 + 9 * 3600 + 100; conferirDia();
  CONFERE(aberturaDia == 114 && aberturaOrigem == AB_VELAS && !precisaAbertura);
  // 7b) velas de 4 h (3 dias) não servem (passam de 1 h): busca
  zerar(); nGraf = 1; graf[0].per = 3; graf[0].n = 18; graf[0].precisa = false;
  for (int i = 0; i < 18; i++) graf[0].v[i] = Vela{M29 - 17 * 14400 + (uint32_t)i * 14400 + 3 * 3600, 1, 0, 0, 0};
  paredeAgora = M29 + 9 * 3600; conferirDia();
  CONFERE(precisaAbertura && aberturaOrigem == AB_NENHUMA);

  // 8) opção ligada no meio do dia: sem abertura, busca; desligada: para de buscar
  zerar(); varDia = false; paredeAgora = M29 + 12 * 3600; conferirDia();
  CONFERE(!precisaAbertura);
  escolherVarDia(true);
  CONFERE(varDia && precisaAbertura);
  escolherVarDia(false);
  CONFERE(!varDia && !precisaAbertura);
  // 8b) ligada esperando a 1ª cotação do dia: não busca, espera
  zerar(); varDia = false; paredeAgora = M29 - 1; conferirDia(); cotacao(1, M29 - 1); passar(1);
  CONFERE(aberturaEsperaStream);
  escolherVarDia(true);
  CONFERE(!precisaAbertura && aberturaEsperaStream);
  // 8c) a abertura vinda do stream vale mesmo com a opção desligada (aparece na página)
  cotacao(7, M29);
  CONFERE(aberturaDia == 7);

  // 9) vela em curso pelo preço em todos os gráficos (1h = 3 min, 6h = 15 min, 1d = 1 h)
  zerar(); nGraf = 3; graf[0].per = 4; graf[1].per = 1; graf[2].per = 2;
  for (int g = 0; g < 3; g++) { graf[g].n = 1; graf[g].v[0] = Vela{M29, 10, 10, 10, 10}; }
  cotacao(12, M29 + 170);                              // mesma vela nos três
  CONFERE(graf[0].n == 1 && graf[0].v[0].h == 12 && graf[1].v[0].c == 12 && graf[2].v[0].h == 12);
  cotacao(9, M29 + 185);                               // vela nova no de 3 min; as outras: mínima
  CONFERE(graf[0].n == 2 && graf[0].v[1].t == M29 + 180 && graf[0].v[1].o == 9);
  CONFERE(graf[1].n == 1 && graf[1].v[0].l == 9 && graf[2].v[0].c == 9);
  ligaGrafico = false; cotacao(50, M29 + 190);         // Gráfico desligado: nada muda
  CONFERE(graf[0].v[1].h == 9);
  CONFERE(velasPeloPreco == 2);

  // 10) 0.7.7: dois pares na Principal, cada um com a sua abertura
  zerar(); nPrinc = 2; princSlot[0] = 0; princSlot[1] = 1; strcpy(parSim[1], "ETHBRL"); atualizarInfoPares();
  paredeAgora = M29 + 10 * 3600; conferirDia();
  CONFERE(parCot[0].ab.precisa && parCot[1].ab.precisa && aberturaPendente() == 0);
  parCot[0].ab.precisa = false;
  CONFERE(aberturaPendente() == 1);
  // virada: o par 0 com cotação contínua espera o stream; o par 1 (última cotação há 2 min) busca
  zerar(); nPrinc = 2; princSlot[0] = 0; princSlot[1] = 1; strcpy(parSim[1], "ETHBRL"); atualizarInfoPares();
  paredeAgora = M29 - 120; conferirDia(); parCot[0].ab.precisa = parCot[1].ab.precisa = false;
  novaCotacao(1, 9000, 8900, M29 - 120);
  passar(119); cotacao(1, M29 - 1); passar(1);
  CONFERE(parCot[0].ab.espera && !parCot[1].ab.espera && parCot[1].ab.precisa);
  novaCotacao(1, 9100, 8900, M29 + 5);             // depois da virada, sem espera: não vira abertura
  CONFERE(parCot[1].ab.v == 0);
  cotacao(5, M29);
  CONFERE(parCot[0].ab.v == 5 && parCot[0].ab.origem == AB_STREAM);
  // um par que não está na Principal não busca abertura
  zerar(); nPrinc = 1; princSlot[0] = 0; strcpy(parSim[2], "XRPBRL"); atualizarInfoPares();
  paredeAgora = M29 + 3600; conferirDia();
  CONFERE(parCot[0].ab.precisa && !parCot[2].ab.precisa);
  nPrinc = 1;

  // 11) 0.7.7: sonda ajustável (20 a 60 s)
  wsSondaIntMs = WS_SONDA_MS; wsUltCotMs = 0; wsCotDesdeSonda = false;
  sondaRespondida(); CONFERE(wsSondaIntMs == 30000);          // mercado parado: sobe
  sondaRespondida(); sondaRespondida(); sondaRespondida(); sondaRespondida();
  CONFERE(wsSondaIntMs == 60000);                               // teto
  msAgora += 40000; sondaCotacao();                             // cotação sem folga (40 s > metade): não desce
  CONFERE(wsSondaIntMs == 60000);
  sondaRespondida(); CONFERE(wsSondaIntMs == 60000);            // houve cotação desde a última sonda: não sobe
  for (int i = 0; i < 30; i++) { msAgora += 1000; sondaCotacao(); }   // cotações a cada 1 s: desce 2 s cada
  CONFERE(wsSondaIntMs == 20000);                               // piso
  sondaRespondida(); CONFERE(wsSondaIntMs == 20000);            // teve cotação: fica
  sondaRespondida(); CONFERE(wsSondaIntMs == 30000);

  printf(falhas ? "%d FALHA(S)\n" : "teste_dia: tudo certo\n", falhas);
  return falhas != 0;
}
