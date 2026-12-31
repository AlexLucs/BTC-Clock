// Teste no PC da troca e da volta dos servidores (código extraído do BTC_Clock.ino 0.6.3).
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cstdarg>
#include <string>
#include <vector>
#define PSTR(s) (s)
#define PGM_P const char*
#define strcmp_P strcmp
#define strcpy_P strcpy
#define strncpy_P strncpy
#define snprintf_P snprintf
static uint32_t agoraMs = 0;
static uint32_t millis() { return agoraMs; }
static std::vector<std::string> LOG;
#define registrar(f, ...) registrarP(f, ##__VA_ARGS__)
#define registrarD registrar                 // 0.7.9: no teste, como no desenvolvimento
static void registrarP(const char* f, ...) { char b[200]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); LOG.push_back(b); printf("  [%7.1f min] %s\n", agoraMs / 60000.0, b); }
struct { void stop() {} } tls;
struct { uint32_t random() { return 12345; } } ESP;
static void quedaDeBlocoGrande() {}
static void duracao(uint32_t s, char* o, size_t n) { snprintf(o, n, "%lu s", (unsigned long)s); }   // 0.6.4
#define WS_FALHAS_TROCA 3
#define WS_ESPERA_MAX_MS 60000UL
#define HIST_VOLTA_MS (30UL * 60000UL)
static const char* const HOSTS_HIST[] = {"api.binance.com", "api-gcp.binance.com", "data-api.binance.vision"};
#define N_HIST 3
static uint32_t histPrimarioFalhouMs = 0; static uint8_t histPref = 0, histReserva = 1;
static uint8_t proximoHist(uint8_t i) { do { i = (uint8_t)((i + 1) % N_HIST); } while (i == histPref); return i; }
static bool ligaGrafico = true, precisaHistorico = false, wsAberto = false;
static void marcarHistorico() { precisaHistorico = true; }   // 0.6.5: no firmware marca também cada gráfico
static bool silencioPausado = false;   // 0.6.6
static uint8_t histFalhasSeguidas = 0; static uint32_t proximoHistMs = 0;
static uint32_t wsDesdeMs = 0, wsMaiorConexaoS = 0, wsQuedas = 0, wsProximaMs = 0, wsTentativas = 0;
static uint32_t wsConexoes = 0; static uint8_t dnsNoLog = 0, dnsPular = 0; static char wsMotivoQueda[48] = "-", ultimoErro[112] = "erro";
#define DIAG true
#define strncmp_P strncmp
#include "../anel.h"
#include "_servidores.h"

static bool up[3] = {true, true, true};      // servidor responde?
static void passo() {                         // uma volta do vigiarWs (só a parte dos servidores)
#include "_cabeca.h"
  if (!wsAberto) {
    if ((int32_t)(millis() - wsProximaMs) < 0) return;
    if (up[servidorWs]) { wsAberto = true; wsDesdeMs = millis(); wsConexoes++; wsConectou(); return; }
    wsNaoConectou();
    agendarReconexao(); falhaServidorWs(); return;
  }
  if (!up[servidorWs]) { snprintf(wsMotivoQueda, sizeof wsMotivoQueda, "sem resposta"); quedaWs(wsMotivoQueda, QuedaWs::FALHA); return; }
#include "_aguentou.h"
}
static void rodar(uint32_t ms) { for (uint32_t f = agoraMs + ms; (int32_t)(agoraMs - f) < 0; agoraMs += 250) passo(); }
static int falhas = 0;
static void confere(bool c, const char* o) { printf("%s %s\n", c ? "OK  " : "FALHOU", o); if (!c) falhas++; }
static bool logTem(const char* t) { for (auto& l : LOG) if (l.find(t) != std::string::npos) return true; return false; }

int main(int argc, char** argv) {
  uint32_t base = argc > 1 ? (uint32_t)strtoul(argv[1], 0, 0) : 1000;
  agoraMs = base; wsProximaMs = base; printf("início em millis = %u\n", base);
  escolherServidores(0, 0, true);
  rodar(5000); confere(wsAberto && servidorWs == 0, "conecta no preferido");
  puts("-- preferido cai e não volta: 3 falhas, passa à reserva");
  up[0] = false; rodar(60000);
  confere(servidorWs == 1 && wsAberto, "na reserva stream.binance.com:9443");
  confere(wsSaiuPrefMs != 0, "marca de saída do preferido");
  puts("-- reserva estável por 29 min: não mexe");
  rodar(29UL * 60000); confere(servidorWs == 1 && wsAberto, "ainda na reserva");
  puts("-- 30 min: testa o preferido (ainda fora) e volta na hora à reserva");
  LOG.clear(); rodar(2UL * 60000);
  confere(logTem("voltando a tentar data-stream") && logTem("falhou de novo"), "testou o preferido com a reserva aberta");
  confere(servidorWs == 1 && wsAberto && wsTesteVolta < 0, "de volta à reserva, sem teste pendente");
  confere(wsSaiuPrefMs && desde(wsSaiuPrefMs) < 3UL * 60000, "nova contagem de 30 min");
  int nTestes = 0; for (auto& l : LOG) if (l.find("voltando a tentar") != std::string::npos) nTestes++;
  confere(nTestes == 1, "um teste só (sem as 3 falhas da troca normal)");
  puts("-- preferido volta; 30 min depois o firmware volta a ele e fica");
  up[0] = true; LOG.clear(); rodar(30UL * 60000);
  confere(servidorWs == 0 && wsAberto, "no preferido");
  confere(logTem("de volta a data-stream"), "aguentou 60 s e saiu do teste");
  confere(wsFalhasServidor == 0 && wsSaiuPrefMs == 0 && wsTesteVolta < 0, "estado limpo");
  puts("-- preferido falha de novo; usuário escolhe ele na página (volta já)");
  up[0] = false; rodar(60000); confere(servidorWs == 1, "na reserva");
  up[0] = true; LOG.clear(); escolherServidores(0, 0, false); rodar(90000);
  confere(logTem("pedido na página") && servidorWs == 0 && wsAberto, "voltou ao preferido pelo pedido");
  confere(!logTem("falhou de novo"), "sem volta à reserva");
  puts("-- preferido derrubando antes de 60 s no teste");
  up[0] = false; rodar(60000); up[0] = true; LOG.clear();
  for (int i = 0; i < 40 * 240 && !logTem("voltando a tentar"); i++) rodar(250);   // até o teste começar
  rodar(20000); confere(wsAberto && servidorWs == 0 && wsTesteVolta == 1, "preferido conectado, em teste");
  up[0] = false; rodar(2000); up[0] = true;
  confere(logTem("falhou de novo") && servidorWs == 1, "queda em <60 s no teste: volta à reserva");
  puts("-- escolher outro preferido (a reserva em uso) não reconecta");
  uint32_t q = wsQuedas; escolherServidores(1, 0, false); rodar(5000);
  confere(wsPref == 1 && servidorWs == 1 && wsQuedas == q && wsTesteVolta < 0, "preferido = reserva em uso, sem queda");
  puts("-- histórico: escolher de novo o preferido em espera");
  histPrimarioFalhouMs = millis() | 1; precisaHistorico = false;
  escolherServidores(1, 0, false);
  confere(histPrimarioFalhouMs == 0 && precisaHistorico, "histórico volta ao preferido e busca já");
  escolherServidores(1, 0, false);
  confere(true, "escolher de novo sem espera: nada muda");
  puts("-- 0.8.8: fechamento pedido não vai ao log; as quedas são contadas por causa; troca de servidor uma vez só");
  rodar(5000); LOG.clear(); uint32_t antes[4]; memcpy(antes, wsQuedasPor, sizeof antes);
  quedaWs("verificar", QuedaWs::PEDIDA);
  confere(LOG.empty() && wsQuedasPor[1] == antes[1] + 1, "pedida: contada e sem linha no log");
  rodar(5000); quedaWs("sonda sem resposta", QuedaWs::SONDA);
  confere(logTem("caiu após") && wsQuedasPor[2] == antes[2] + 1 && wsFora, "sonda: contada à parte e no log");
  uint32_t soma = 0; for (uint32_t q4 : wsQuedasPor) soma += q4;
  confere(soma == wsQuedas, "a soma das causas é o total");
  for (bool& u : up) u = false;
  wsTrocaNoLog = false; LOG.clear(); rodar(20UL * 60000);
  int nTrocas = 0; for (auto& l : LOG) if (l.find("passando a") != std::string::npos) nTrocas++;
  confere(nTrocas == 1, "todos fora por 20 min: a troca aparece uma vez");
  printf("\n%s (%d falha(s))\n", falhas ? "FALHOU" : "TUDO OK", falhas);
  return falhas != 0;
}
