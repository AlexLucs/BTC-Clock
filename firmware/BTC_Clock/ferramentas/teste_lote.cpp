// Teste (código extraído do BTC_Clock.ino por extrair_lote.py) do lote do histórico em passos (0.6.6):
// um gráfico ou a abertura do dia por chamada, com a conexão aberta entre os passos; gráficos com a mesma
// vela copiam; falha no meio mantém o que chegou e tenta a reserva; buffer que sobe tenta de novo já;
// desistência com espera; Gráfico desligado só com a abertura; configuração que muda no meio;
// 0.6.8: período tirado antes de ser buscado e período que só copia (o lote não pode ficar preso).
// Uso: py extrair_lote.py ; g++ -std=c++17 -I.. teste_lote.cpp ../tela.cpp -o teste_lote ; ./teste_lote
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdarg>
#include <cmath>
#include <ctime>
#include <string>
#include <vector>

static uint32_t msAgora = 5000, paredeAgora = 1795921200 + 12 * 3600;   // 29/11 12:00
static uint32_t millis() { return msAgora; }
static time_t relogio(time_t*) { return paredeAgora; }
#define time(x) relogio(x)
static uint32_t desde(uint32_t marca) { uint32_t d = millis() - marca; return d > 0xFFFFFC17UL ? 0 : d; }
static uint32_t agoraParede() { return paredeAgora; }
#define PSTR(x) x
#define snprintf_P snprintf
static std::vector<std::string> logs;
#define registrar(f, ...) registrarP(f, ##__VA_ARGS__)
#define CURTO(host) (int)strcspn(host, "."), host
#define registrarD registrar                 // 0.7.9: no teste, como no desenvolvimento
static void registrarP(const char* fmt, ...) { char b[200]; va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap); logs.push_back(b); }
static char ultimoErro[112] = "";
#define falha(f, ...) snprintf(ultimoErro, sizeof ultimoErro, f, ##__VA_ARGS__)
static void milhar(long long v, char* out, size_t n) { snprintf(out, n, "%lld", v); }
static void carimbo(char* out, size_t n) { snprintf(out, n, "agora"); }
#include "../graficos.h"
#include "../pares.h"                 // 0.7.6
#include "../tela.h"
#define MAX_VELAS MAX_VELAS_GRAF

// --- conexão e servidores simulados ---
struct Tls { bool aberta = false; int fechou = 0; void stop() { if (aberta) fechou++; aberta = false; } } tls;
struct { int s = 3; int status() { return s; } } WiFi;
#define WL_CONNECTED 3
static const char* const HOSTS_HIST[] = {"api.binance.com", "api-gcp.binance.com", "data-api.binance.vision"};
#define N_HIST 3
#define HIST_VOLTA_MS (30UL * 60000UL)
#define HIST_ESPERA_MIN_MS 30000UL
#define HIST_ESPERA_MAX_MS 600000UL
static const uint16_t TAM_RX[4] = {4096, 6144, 8192, 16384};
static uint8_t niveis[N_HIST];
static uint8_t& nivelDe(const char* h) { for (int i = 0; i < N_HIST; i++) if (!strcmp(h, HOSTS_HIST[i])) return niveis[i]; return niveis[0]; }
static uint32_t histPrimarioFalhouMs = 0; static uint8_t histPref = 0, histReserva = 1, hostHist = 0;
static uint8_t proximoHist(uint8_t i) { do { i = (uint8_t)((i + 1) % N_HIST); } while (i == histPref); return i; }
static const char* hostHistAtual = "";
static uint8_t memVolta = 0; enum : uint8_t { MV_HIST = 2 };

// histórico simulado: o pedido "falha" quando o servidor está na lista de falhas (ou sobe o nível)
struct Acumulo { uint32_t baseT; float prefH, prefL; };
struct LeitorVelas { uint8_t prof, campo, nTok; char tok[24]; Vela atual; Vela* destino; uint8_t n, max;
                     uint32_t seg; Acumulo acum; uint16_t nBase; uint32_t ultimaBaseT; };
static int pedidos = 0;
static int falharEm[N_HIST];               // pedidos que ainda falham, por servidor (-1 = sempre)
static bool subirUmaVez = false;
static bool pedirVelasHttp(const char* caminho, LeitorVelas& L);
static uint8_t lotePedidosAgora = 0;
typedef bool (*PedirVelas)(const char*, LeitorVelas&);
static bool historicoPaginado(const char* sim, const char* iv, uint32_t baseS, uint16_t total, uint32_t agora, bool, LeitorVelas& L, PedirVelas pedir) {
  uint16_t lotes = (total + 15) / 16;
  for (uint16_t k = 0; k < lotes; k++) {
    if (!pedir(iv, L)) return false;
    uint16_t q = total - k * 16 < 16 ? total - k * 16 : 16;
    for (uint16_t i = 0; i < q && L.n < L.max; i++) {
      uint32_t t = (agora / baseS - (total - 1) + k * 16 + i) * baseS;
      L.destino[L.n++] = Vela{t, 100, 101, 99, 100};
    }
  }
  return true;
}
static bool pedirVelasHttp(const char* caminho, LeitorVelas& L) {
  lotePedidosAgora++; pedidos++;
  int h = 0; while (strcmp(hostHistAtual, HOSTS_HIST[h])) h++;
  if (subirUmaVez) { subirUmaVez = false; nivelDe(hostHistAtual)++; tls.aberta = false; snprintf(ultimoErro, sizeof ultimoErro, "registro grande"); return false; }
  if (falharEm[h]) { if (falharEm[h] > 0) falharEm[h]--; tls.aberta = false; snprintf(ultimoErro, sizeof ultimoErro, "falha %s", hostHistAtual); return false; }
  tls.aberta = true;
  if (strstr(caminho, "startTime=")) {     // abertura do dia: vela de 1 h das 00:00
    unsigned long t; sscanf(strstr(caminho, "startTime=") + 10, "%lu", &t);
    L.destino[0] = Vela{(uint32_t)(t / 1000), 335883, 0, 0, 0}; L.n = 1;
  }
  return true;
}

static Grafico graf[MAX_GRAF]; static uint8_t nGraf = 0;
static bool ligaGrafico = true, varDia = false, precisaHistorico = false;
static char chaveGrafico[96];
static uint8_t loteGraficos = 0, lotePedidos = 0, histFalhasSeguidas = 0;
static uint16_t loteVelas = 0; static bool loteAbertura = false;
static uint32_t historicoOk = 0, historicoFalha = 0, historicoMs = 0, historicoMsMax = 0, proximoHistMs = 0;
static char historicoQuando[20];
enum : uint8_t { AB_NENHUMA, AB_STREAM, AB_VELAS, AB_HISTORICO };
static uint32_t aberturaDiaT = 0, aberturaPedidos = 0, aberturaFalhas = 0;
// 0.7.7: cotação inicial pelo REST (httpGet simulado: corpo do ticker MINI)
#define PROGMEM
#define memcpy_P memcpy
static bool temDado = false;
static uint32_t falhasSeguidas = 0;
static int pedidosTicker = 0; static bool tickerFalha = false;
typedef bool (*AoCorpo)(const char* p, size_t n, void* ctx);
static bool httpGet(const char* host, const char* caminho, AoCorpo aoCorpo, void* ctx, bool) {
  pedidosTicker++; pedidos++;
  if (tickerFalha) { falhasSeguidas++; return false; }
  tls.aberta = true;
  const char* c = "{\"symbol\":\"XRPBRL\",\"openPrice\":\"12.00000000\",\"highPrice\":\"13\",\"lastPrice\":\"12.34500000\"}";
  return aoCorpo(c, strlen(c), ctx);
}
static bool campoNumero(const char* js, const char* nome, double& v) {
  char k[24]; snprintf(k, sizeof k, "\"%s\":\"", nome);
  const char* p = strstr(js, k); if (!p) return false;
  v = atof(p + strlen(k)); return true;
}
#include "_lote.h"
#define aberturaDia          parCot[0].ab.v
#define aberturaOrigem       parCot[0].ab.origem
#define aberturaEsperaStream parCot[0].ab.espera
#define precisaAbertura      parCot[0].ab.precisa

static int falhas = 0;
#define CONFERE(c) do { if (!(c)) { printf("FALHOU linha %d: %s\n", __LINE__, #c); falhas++; } } while (0)

// períodos (posição em PERIODOS): 0 = 4h (15m), 1 = 6h (15m), 2 = 1d (1h), 6 = 2h (5m)
static void montar(std::vector<uint8_t> pers) {
  uint32_t dur[N_PERIODOS]; for (uint8_t i = 0; i < N_PERIODOS; i++) dur[i] = PER(i).n * PER(i).seg;
  uint8_t l[3], par[3] = {0, 0, 0}, ix[3], ord[3]; uint8_t k = 0;   // 0.7.7: lista (período, par), todos do par 0
  for (auto p : pers) l[k++] = p;
  ordenarGraficos(l, k, dur, ix);
  for (uint8_t i = 0; i < k; i++) ord[i] = l[ix[i]];
  memset(graf, 0, sizeof graf); nGraf = 0;
  reordenarGraficos(graf, nGraf, ord, par, k);
  precisaHistorico = true;
}
static void zerar() {
  logs.clear(); pedidos = 0; tls = Tls(); memset(falharEm, 0, sizeof falharEm); memset(niveis, 0, sizeof niveis);
  histPrimarioFalhouMs = 0; histPref = 0; histReserva = 1; loteAtivo = false; varDia = false; precisaAbertura = false;
  for (auto& p : parCot) p = ParCot();
  parCot[0].temDado = true;                // 0.7.7: sem a cotação inicial nestes testes (tem o próprio, no fim)
  ligaGrafico = true; aberturaDia = 0; aberturaDiaT = 0; historicoOk = historicoFalha = 0; histFalhasSeguidas = 0;
}
// roda o loop: um passo por volta, como o vigiarWs; devolve quantas voltas
static int rodar(int max = 50) {
  int v = 0;
  while (precisaBusca() && (int32_t)(millis() - proximoHistMs) >= 0 && v < max) { buscarHistorico(); v++; msAgora += 50; }
  return v;
}

int main() {
  setenv("TZ", "<-03>3", 1); tzset();

  // 1) 3 gráficos de intervalos diferentes: 3 voltas, 6 pedidos, conexão fechada só no fim
  zerar(); montar({6, 1, 2});              // 2h, 6h, 1d
  int v = rodar();
  CONFERE(v == 3 && pedidos == 6 && tls.fechou == 1 && !tls.aberta && !loteAtivo);
  CONFERE(!precisaHistorico && graf[0].n == 24 && graf[1].n == 24 && graf[2].n == 24 && historicoOk == 1);
  CONFERE(loteGraficos == 3 && loteVelas == 72 && lotePedidos == 6);

  // 2) 4h e 6h (mesma vela de 15 min): um pedido só; o 4 h copia as 16 últimas
  zerar(); montar({0, 1});
  v = rodar();
  CONFERE(v == 1 && pedidos == 2 && graf[0].n == 16 && graf[1].n == 24 && graf[0].v[0].t == graf[1].v[8].t);

  // 3) 3 gráficos + abertura do dia: 4 voltas, a abertura vem do pedido próprio (1d tem a vela das 00:00?)
  zerar(); montar({6, 1, 3});              // 2h, 6h, 3d: nenhum com vela de 1 h às 00:00
  varDia = true; precisaAbertura = true; aberturaDiaT = 1795921200;
  v = rodar();
  CONFERE(v == 4 && aberturaDia == 335883 && aberturaOrigem == AB_HISTORICO && !precisaAbertura && tls.fechou == 1);
  // 3b) com o 1 dia carregado, a abertura vem das velas (sem pedido)
  zerar(); montar({2}); varDia = true; precisaAbertura = true; aberturaDiaT = 1795921200;
  v = rodar();
  CONFERE(v == 1 && pedidos == 2 && aberturaOrigem == AB_VELAS);

  // 4) Gráfico desligado: só a abertura (1 volta, 1 pedido)
  zerar(); montar({2}); ligaGrafico = false; varDia = true; precisaAbertura = true; aberturaDiaT = 1795921200;
  v = rodar();
  CONFERE(v == 1 && pedidos == 1 && aberturaOrigem == AB_HISTORICO && graf[0].n == 0);

  // 5) o preferido falha no 2º gráfico: o 1º fica, a reserva busca o resto
  zerar(); montar({6, 1, 2}); falharEm[0] = -1;
  // a 1ª busca do preferido falha logo: o 1º gráfico também vai pela reserva
  v = rodar();
  CONFERE(!precisaHistorico && historicoOk == 1 && hostHist == 1 && histPrimarioFalhouMs != 0);
  CONFERE(graf[0].n == 24 && graf[2].n == 24);
  // 5b) falha só no 3º pedido do preferido (meio do 2º gráfico)
  zerar(); montar({6, 1, 2}); falharEm[0] = 0;
  { int pedidosOk = 0; (void)pedidosOk; }
  rodar(1);                                // 1º gráfico ok pelo preferido
  CONFERE(!graf[0].precisa && graf[1].precisa && loteAtivo && tls.aberta);
  falharEm[0] = -1;
  rodar();
  CONFERE(!precisaHistorico && hostHist == 1 && !graf[1].precisa && !graf[2].precisa && !loteAtivo);

  // 6) registro grande: o nível sobe e tenta de novo já no mesmo servidor
  zerar(); montar({2}); subirUmaVez = true;
  v = rodar();
  CONFERE(v == 2 && hostHist == 0 && niveis[0] == 1 && historicoOk == 1);

  // 7) todos falham: desiste com espera (30 s), sem travar o loop
  zerar(); montar({2}); falharEm[0] = falharEm[1] = falharEm[2] = -1;
  v = rodar();
  CONFERE(v == 2 && !loteAtivo && historicoFalha == 1 && precisaHistorico && (int32_t)(proximoHistMs - millis()) > 25000);
  msAgora += 31000; falharEm[0] = falharEm[1] = falharEm[2] = 0; histPrimarioFalhouMs = 0;
  v = rodar();
  CONFERE(!precisaHistorico && historicoOk == 1 && histFalhasSeguidas == 0);

  // 8) configuração muda no meio: o vigiarWs encerra o lote (conexão fechada, sem passo pendente)
  zerar(); montar({6, 1, 2}); rodar(1);
  CONFERE(loteAtivo && tls.aberta);
  ligaGrafico = false;                     // nada mais a buscar
  if (loteAtivo && !precisaBusca()) encerrarLote();
  CONFERE(!loteAtivo && !tls.aberta);
  ligaGrafico = true; precisaHistorico = true; for (auto& g : graf) if (g.per != GRAF_VAZIO) g.precisa = true;
  v = rodar();
  CONFERE(v == 3 && !precisaHistorico && loteGraficos == 3);   // o lote recomeça do zero

  // 9) 0.6.8: período tirado no meio do lote, antes de ser buscado (aparelho, 29/11 21:00): 6h, 1d e
  // 1 semana; depois de 6h e 1d, a 1 semana sai. Até a 0.6.7 o passo não achava nada para buscar e
  // dizia "continua" para sempre (o WebSocket nunca abria).
  zerar(); montar({1, 2, 7}); rodar(2);
  CONFERE(loteAtivo && tls.aberta && graf[2].precisa);
  { const uint8_t ord[2] = {1, 2}, par[2] = {0, 0}; reordenarGraficos(graf, nGraf, ord, par, 2); }   // 6h, 1d
  int p0 = pedidos; v = rodar();
  CONFERE(v <= 2 && !loteAtivo && !precisaHistorico && !tls.aberta && pedidos == p0 && historicoOk == 1);
  CONFERE(graf[0].n == 24 && graf[1].n == 24);

  // 10) período novo que só copia de outro já carregado (4 h com o 6 h): sem pedido, lote termina
  zerar(); montar({1}); rodar();
  { const uint8_t ord[2] = {0, 1}, par[2] = {0, 0}; reordenarGraficos(graf, nGraf, ord, par, 2); }   // 4h, 6h
  precisaHistorico = true; p0 = pedidos; v = rodar();
  CONFERE(v <= 2 && !loteAtivo && !precisaHistorico && pedidos == p0 && graf[0].n == 16 && !graf[0].precisa);

  // 0.7.7: 1 dia de dois pares: cada um busca o seu (sem copiar de outro par); 4 h e 6 h de pares diferentes também
  zerar(); strcpy(parSim[1], "ETHBRL"); atualizarInfoPares(); parCot[1].temDado = true;
  memset(graf, 0, sizeof graf); nGraf = 0;
  { const uint8_t ord[3] = {0, 1, 2}, par[3] = {1, 0, 1}; reordenarGraficos(graf, nGraf, ord, par, 3); }   // 4h ETH, 6h BTC, 1d ETH
  precisaHistorico = true;
  int vp = rodar();
  CONFERE(vp == 3 && pedidos == 1 + 2 + 2 && graf[0].n == 16 && graf[1].n == 24 && graf[2].n == 24);
  zerar(); strcpy(parSim[1], "ETHBRL"); atualizarInfoPares(); parCot[1].temDado = true;
  memset(graf, 0, sizeof graf); nGraf = 0;
  { const uint8_t ord[2] = {0, 1}, par[2] = {0, 0}; reordenarGraficos(graf, nGraf, ord, par, 2); }   // 4h e 6h do mesmo par
  precisaHistorico = true;
  vp = rodar();
  CONFERE(vp == 1 && pedidos == 2 && graf[0].n == 16);  // o 4 h copia do 6 h

  // 0.7.7: cotação inicial de um par da Principal sem cotação (uma tentativa; falha não conta)
  zerar(); montar({2}); graf[0].n = 24; graf[0].precisa = false; precisaHistorico = false;
  strcpy(parSim[1], "XRPBRL"); strcpy(parSim[2], "SOLBRL"); atualizarInfoPares();
  nPrinc = 2; princSlot[0] = 0; princSlot[1] = 1; pedidosTicker = 0; falhasSeguidas = 0;
  int vi = rodar();
  CONFERE(vi == 1 && pedidosTicker == 1 && parCot[1].temDado && fabs(parCot[1].preco - 12.345) < 1e-9);
  CONFERE(fabs(parCot[1].var24 - 2.875) < 1e-6 && tls.fechou == 1);
  CONFERE(rodar() == 0 && pedidosTicker == 1);
  nPrinc = 3; princSlot[2] = 2; tickerFalha = true;
  vi = rodar();
  CONFERE(vi == 1 && pedidosTicker == 2 && !parCot[2].temDado && parCot[2].inicialFeita && falhasSeguidas == 0);
  CONFERE(rodar() == 0);                   // não insiste: o stream traz o preço quando mudar
  tickerFalha = false; nPrinc = 1;

  printf(falhas ? "%d FALHA(S)\n" : "teste_lote: tudo certo\n", falhas);
  return falhas != 0;
}
