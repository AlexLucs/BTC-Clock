// O que vai ao log numa queda da internet: DNS uma vez por queda, causa e duração na volta, destino do redirecionamento,
// volta longa uma vez, nomes curtos. No fim, repete a queda de 27/12/2026 e mede o espaço no anel.
// Uso: py extrair_queda.py ; g++ -std=c++17 -I.. teste_queda.cpp -o teste_queda ; ./teste_queda
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <strings.h>
#include <string>
#include "../anel.h"
#include "../estat.h"
#define PROGMEM
#define PSTR(s) (s)
#define PGM_P const char*
#define snprintf_P snprintf
#define vsnprintf_P vsnprintf
#define strncpy_P strncpy
#define strcpy_P strcpy
#define strncmp_P strncmp
#define strncasecmp_P strncasecmp
#define DIAG true
#define registrar(f, ...) registrarP(PSTR(f), ##__VA_ARGS__)
#define registrarD registrar
#define erro(f, ...) erroP(PSTR(f), ##__VA_ARGS__)
#define WS_FALHAS_TROCA 3
#define WS_ESPERA_MAX_MS 60000UL
#define HIST_VOLTA_MS (30UL * 60000UL)

static uint32_t ms_ = 1000, parede = 0; static bool ntpOk = true;
static uint32_t millis() { return ms_; }
static uint32_t agoraParede() { return parede; }
static void delay(uint32_t n) { ms_ += n; }
static time_t horaPc() { return (time_t)parede; }   // função: "parede" também é parâmetro no .ino
#define time(x) horaPc()
static uint32_t desde(uint32_t marca) { uint32_t d = millis() - marca; return d > 0xFFFFFC17UL ? 0 : d; }
static void tempo(uint32_t us, char* o, size_t n) { snprintf(o, n, "%u,%02u s", us / 1000000, us / 10000 % 100); }
static AnelTexto<1536> logAnel;
static char ultimoErro[112] = ""; static uint32_t ultimoErroT = 0;
struct { uint32_t random() { return 12345; } } ESP;
struct TlsEnxuto { static void (*aoEsperar)(); }; void (*TlsEnxuto::aoEsperar)() = nullptr;
struct { std::string rx; size_t p = 0; bool aberta = true; void stop() {} bool connected() { return aberta || p < rx.size(); }
         int read() { return p < rx.size() ? (uint8_t)rx[p++] : -1; } } tls;
static void quedaDeBlocoGrande() {}
struct IPAddress { uint32_t v = 0; IPAddress(uint32_t x = 0) : v(x) {} bool isSet() const { return v; }
                   operator uint32_t() const { return v; } };
static IPAddress dnsPrincipal(9), dnsRoteador(1); static bool okPrincipal = true, okRoteador = false;
static uint32_t ipHost[4] = {0, 0, 0, 0}; static uint8_t indiceHost(const char*) { return 0; }
static IPAddress dnsLocal; static bool localPrincipal = false, localRoteador = false;   // responde com o IP do roteador
static void textoIp(const IPAddress&, char* b, size_t n) { snprintf(b, n, "192.168.101.1"); }
static uint32_t dnsPeloPrincipal, dnsPeloRoteador, dnsPeloUltimoIp, dnsFalhas, dnsUltimoMs;
static Estat<40> stDns(2, 0); static Estat<36> stRssi(-100, 2);
static int consultas = 0;
static bool consultarDns(const IPAddress& s, const char*, IPAddress& ip) {
  consultas++;
  if (s.v == 9 ? localPrincipal : localRoteador) { dnsLocal = 77; ms_ += 50; return false; }
  bool ok = s.v == 9 ? okPrincipal : okRoteador; if (ok) ip = 5; ms_ += ok ? 50 : 1500; return ok; }
static bool silencioPausado, wsAberto; static uint8_t histFalhasSeguidas; static uint32_t proximoHistMs;
static void marcarHistorico() {}
static uint32_t wsDesdeMs, wsMaiorConexaoS, wsQuedas, wsProximaMs, wsTentativas, wsConexoes;
static char wsMotivoQueda[48] = "-";
static uint8_t memVoltaAnterior; static uint32_t voltaLongaLogMs; static char webRotaAnterior[8] = "";
static uint32_t rodizioLogMs; static uint16_t durPrincipalS = 20, durGraficoS = 10;
static bool ligaPrincipal = true, ligaGrafico = false, intercalar = true;
static bool webEnvioCortado = false;
#include "_queda.h"

static int falhas = 0;
static void confere(bool c, const char* o) { printf("%s %s\n", c ? "OK    " : "FALHOU", o); if (!c) falhas++; }
static std::string log_() {                 // o texto das linhas, sem a hora
  std::string s; char b[200];
  logAnel.percorrerLinhas(b, sizeof b, [&](char* p, size_t k) { s.append(p + TAM_CARIMBO, k - TAM_CARIMBO); });
  return s;
}
static void limpar() { logAnel = {}; }
static bool e(const char* esperado, const char* o) {
  bool ok = log_() == esperado; confere(ok, o);
  if (!ok) printf("  esperado:\n%s  veio:\n%s", esperado, log_().c_str());
  return ok;
}
static void conectar() { wsAberto = true; wsDesdeMs = millis(); wsConexoes++; wsConectou(); }
static bool responder(const char* r, bool aberta = false) { tls.rx = r; tls.p = 0; tls.aberta = aberta; return lerRespostaWs(millis() + 8000); }
static void falhar(const char* r) { responder(r); wsNaoConectou(); falhaServidorWs(); }

int main() {
  setenv("TZ", "<-03>3", 1); tzset();
  const char* DS = "data-stream.binance.vision"; IPAddress ip;

  puts("-- primeira conexão e queda curta");
  conectar(); e("WS: conectado a data-stream\n", "primeira conexão com o nome curto");
  limpar(); ms_ += 3600000; quedaWs("fechada pela Binance", QuedaWs::FALHA); ms_ += 5000; conectar();
  e("WS: caiu após 1 h 00 min (fechada pela Binance)\nWS: voltou em 5 s\n", "queda curta: só a duração");
  limpar(); quedaWs("buscar", QuedaWs::PEDIDA); conectar(); e("", "fechamento pedido: nada");

  puts("-- causa das falhas");
  wsFalhasServidor = 0;
  ms_ += 3600000; quedaWs("silêncio", QuedaWs::SILENCIO); limpar();
  ms_ += 4000; falhar("HTTP/1.1 503 Service Unavailable\r\n\r\n"); ms_ += 4000; conectar();
  e("WS: voltou em 8 s, 1 falha (HTTP 503)\n", "uma falha");
  ms_ += 3600000; quedaWs("silêncio", QuedaWs::SILENCIO); limpar();
  falhar("HTTP/1.1 503 X\r\n\r\n"); falhar("HTTP/1.1 307 \r\nServer: x\r\nlocation:  http://192.168.0.1/login.html?id=9\r\n\r\n");
  erro("%s: sem resposta", "api.binance.com"); ms_ += 60000; conectar();
  e("WS: voltou em 1 min 0 s, 2 falhas (última: HTTP 307 para 192.168.0.1/login.html)\n", "destino do redirecionamento; erro alheio não entra");
  ms_ += 3600000; quedaWs("silêncio", QuedaWs::SILENCIO); limpar();
  erro("TLS %d (%s) em %s, 4000 ms, heap 1 B", -2, "TCP não conectou", DS); wsNaoConectou(); conectar();
  e("WS: voltou em 0 s, 1 falha (TLS -2 (TCP não conectou))\n", "TLS sem os detalhes");
  ms_ += 3600000; quedaWs("silêncio", QuedaWs::SILENCIO); limpar();
  erro("DNS sem resposta para %s", DS); wsNaoConectou(); conectar();
  e("WS: voltou em 0 s, 1 falha (DNS sem resposta)\n", "DNS sem o nome");
  ms_ += 3600000; quedaWs("silêncio", QuedaWs::SILENCIO); wsFalhasServidor = 0; for (int i = 0; i < 3; i++) falhar(""); limpar(); conectar();
  e("WS: voltou a stream:9443 em 0 s, 3 falhas (última: sem resposta)\n", "voltou em outro servidor: diz qual");
  servidorWs = 0; wsSaiuPrefMs = 0;

  puts("-- resposta do servidor");
  confere(responder("HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\n\r\n", true), "101 aceita");
  confere(!responder("HTTP/1.1 307 \r\nLocation: /a\x01\"b\r\n\r\n") && !strcmp(ultimoErro, "WS: HTTP 307 para /a"), "caractere de controle encerra o destino");
  confere(!responder("HTTP/1.1 307 \r\n\r\n") && !strcmp(ultimoErro, "WS: HTTP 307"), "sem Location");
  confere(!responder("") && !strcmp(ultimoErro, "WS: sem resposta"), "sem resposta não repete a linha da tentativa anterior");
  confere(!responder("lixo\r\n") && !strcmp(ultimoErro, "WS: resposta inválida (lixo)"), "resposta que não é HTTP");
  confere(!responder("HTTP/1.1 101 X\r\nUpgrade: web") && !strcmp(ultimoErro, "WS: cabeçalho incompleto"), "cabeçalho cortado");
  std::string g = "HTTP/1.1 302 X\r\nLocation: https://" + std::string(300, 'a') + "\r\n\r\n";
  limpar(); responder(g.c_str()); wsFora = true; wsForaMs = millis(); wsNaoConectou(); conectar();
  confere(strlen(wsCausa) == sizeof wsCausa - 1 && log_().size() < 132, "destino comprido cortado");

  puts("-- partida sem internet");
  wsConexoes = 0; limpar(); ipHost[0] = 0; okPrincipal = okRoteador = false;
  for (int i = 0; i < 2; i++) { resolverHost(DS, ip); wsNaoConectou(); ms_ += 5000; }
  conectar();
  e("WS: não conectou (DNS sem resposta para data-stream.binance.vision)\nWS: conectado a data-stream em 13 s, 2 falhas (última: DNS sem resposta)\n", "partida");

  puts("-- DNS: uma vez por queda");
  limpar(); ipHost[0] = 7;
  for (int i = 0; i < 4; i++) resolverHost(DS, ip);
  e("DNS: sem resposta; usado o último IP de data-stream\n", "repetição não aparece");
  dnsPular = 0;   // aqui interessa só o log: consulta sempre
  okRoteador = true; resolverHost(DS, ip); okRoteador = false; resolverHost(DS, ip); dnsPular = 0; okRoteador = true; resolverHost(DS, ip);
  e("DNS: sem resposta; usado o último IP de data-stream\nDNS: o principal não respondeu; usado o da rede\n", "cada caso uma vez, mesmo alternando");
  okPrincipal = true; resolverHost(DS, ip); okPrincipal = okRoteador = false; limpar(); resolverHost(DS, ip);
  e("DNS: sem resposta; usado o último IP de data-stream\n", "o principal respondeu: a falha seguinte aparece");
  conectar(); limpar(); resolverHost(DS, ip);
  e("DNS: sem resposta; usado o último IP de data-stream\n", "depois da volta do WebSocket também");

  puts("-- DNS: na queda, direto ao último IP");
  auto custo = [&]() { uint32_t t = millis(); consultas = 0; resolverHost(DS, ip); return millis() - t; };
  okPrincipal = true; okRoteador = false; ipHost[0] = 7; dnsPular = 0; resolverHost(DS, ip); okPrincipal = false;
  confere(custo() == 3000 && consultas == 2 && ip.v == 7, "1ª falha: consulta os dois e usa o último IP");
  confere(custo() == 0 && custo() == 0 && !consultas && ip.v == 7, "as 2 tentativas seguintes não esperam o DNS");
  confere(custo() == 3000 && consultas == 2, "depois consulta de novo");
  custo(); custo(); okPrincipal = true;
  confere(custo() == 50 && ip.v == 5 && custo() == 50 && consultas == 1, "o DNS voltou: IP novo e consulta normal");
  okPrincipal = false; custo(); conectar();
  confere(custo() == 3000, "depois da volta do WebSocket consulta sempre");
  ipHost[0] = 0; confere(custo() == 3000 && consultas == 2, "sem IP conhecido, consulta mesmo na queda");
  ipHost[0] = 7; dnsPular = 0;

  puts("-- roteador sem internet devolve o próprio IP");
  auto tenta = [&]() { uint32_t t = millis(); consultas = 0; bool r = resolverHost(DS, ip); confere(!r && consultas == 2 && millis() - t == 1550, "falha na hora, sem conectar e perguntando aos dois"); };
  ms_ += 3600000; quedaWs("conexão fechada", QuedaWs::FALHA); limpar(); stDns.zerar(); ip = 3; dnsFalhas = 0;
  localRoteador = true; for (int i = 0; i < 3; i++) { tenta(); wsNaoConectou(); }
  confere(ip.v == 3 && ipHost[0] == 7 && !dnsPular && dnsFalhas == 3 && !stDns.n, "o último IP bom fica; conta como falha");
  okPrincipal = true; confere(custo() == 50 && ip.v == 5, "a internet voltou: a 1ª consulta já resolve");
  limpar(); ms_ += 60000; conectar();
  confere(log_().find("3 falhas (última: sem internet: DNS devolveu 192.168.101.1)\n") != std::string::npos, "a causa inteira no log");
  okPrincipal = false; localPrincipal = true; localRoteador = false; okRoteador = true;
  confere(resolverHost(DS, ip) && ip.v == 5, "só o principal devolve IP local: vale o outro");
  localPrincipal = okRoteador = false; resolverHost(DS, ip);
  confere(ip.v == 7 && dnsPular == DNS_PULAR, "nenhum responde: último IP, como antes");
  ipNovoHost = DS; ipNovo = 99; confere(ipHost[0] == 7, "conectar não troca o último IP"); guardarIp(); confere(ipHost[0] == 99, "só a resposta certa troca");
  ipHost[0] = 7; dnsPular = 0;

  puts("-- DNS: tempo só das respostas");
  stDns.zerar(); okPrincipal = true; for (int i = 0; i < 22; i++) resolverHost(DS, ip);
  okPrincipal = false; for (int i = 0; i < 20; i++) { dnsPular = 0; resolverHost(DS, ip); }
  confere(stDns.n == 22 && stDns.maxv == 50 && dnsUltimoMs == 50, "22 respostas e 20 falhas: P50, máximo e último só das respostas");
  ipHost[0] = 0; resolverHost(DS, ip); ipHost[0] = 7; confere(stDns.n == 22, "falha sem IP conhecido também fica fora");
  dnsPular = 0;

  puts("-- pior sinal com a hora");
  parede = 1000; notarSinal(-43); confere(rssiMinT == 1000 && rssiMinMs, "a 1ª amostra tem hora");
  parede = 2000; notarSinal(-43); confere(rssiMinT == 1000, "igual não muda a hora");
  parede = 3000; notarSinal(-79); parede = 4000; notarSinal(-50); confere(rssiMinT == 3000 && stRssi.minv == -79, "a hora é a do pior");
  parede = 0;

  puts("-- volta longa: uma por queda");
  auto longa = [](uint8_t mv) { ms_ += 61000; memVoltaAnterior = mv; registrarVoltaLonga(7380000); };
  ms_ += 3600000; quedaWs("silêncio", QuedaWs::SILENCIO); limpar();
  longa(MV_WS | MV_TELA); longa(MV_WS | MV_TELA); longa(MV_HIST);
  e("volta longa: 7,38 s (conexão do WS, desenho)\n", "só a primeira da rede");
  longa(MV_WEB); confere(log_().find("(página)") != std::string::npos, "outra causa continua aparecendo");
  limpar(); webEnvioCortado = true; longa(MV_WEB | MV_TELA); e("", "a do envio cortado não repete");
  webEnvioCortado = false; limpar();
  conectar(); longa(MV_WS); e("WS: voltou em 5 min 5 s\n", "a da própria reconexão também não repete");
  wsEstavel(); limpar(); longa(MV_HIST); e("volta longa: 7,38 s (histórico)\n", "depois da queda volta a aparecer");

  puts("-- rodízio");
  limpar(); registrarRodizio(); ligaGrafico = true; registrarRodizio(); intercalar = false; registrarRodizio(); ligaPrincipal = false; registrarRodizio();
  e("rodízio: Principal 20 s, gráficos desligados\nrodízio: Principal 20 s, gráficos 10 s, intercalados\n"
    "rodízio: Principal 20 s, gráficos 10 s\nrodízio: Principal desligada, gráficos 10 s\n", "só o que está ligado");
  ligaPrincipal = true; ligaGrafico = false; intercalar = true;

  puts("-- a queda de 27/12/2026 (1.530 B no log da 0.8.8)");
  limpar(); wsConexoes = 5; servidorWs = 0; wsFalhasServidor = 0; ms_ += 3600000; voltaLongaLogMs = 0;
  auto as = [](uint32_t dia, int h, int m, int s) { uint32_t t = 1798081200 + (dia - 24) * 86400 + h * 3600 + m * 60 + s;
    if (parede) ms_ += (t - parede) * 1000; parede = t; };
  as(25, 5, 0, 5); memVoltaAnterior = MV_HIST | MV_TELA; wsFora = false; registrarVoltaLonga(3750000);
  as(25, 5, 0, 8); wsFora = true; wsForaMs = millis() - 5000; conectar();
  as(27, 5, 5, 1); quedaWs("fechada pela Binance", QuedaWs::FALHA); as(27, 5, 5, 6); conectar(); wsEstavel();
  as(27, 15, 31, 55); registrarRodizio(); as(27, 15, 31, 59); registrar("Principal: %s", "BTC/BRL, ETH/BRL");
  as(27, 15, 32, 0); quedaWs("trocar", QuedaWs::PEDIDA); conectar();
  as(27, 18, 10, 52); registrar("configuração salva (gravação %lu)", 96UL);
  as(27, 18, 31, 25); quedaWs("silêncio", QuedaWs::SILENCIO);
  int seg[] = {88, 96, 104, 140, 148, 157, 197, 205};
  for (int i = 0; i < 8; i++) {
    as(27, 18, 30, seg[i]); resolverHost(DS, ip);
    if (i < 7) falhar(i == 6 ? "HTTP/1.1 307 \r\nLocation: http://192.168.0.1/\r\n\r\n" : "");
    if (i == 0 || i == 5) { ms_ += 4000; memVoltaAnterior = MV_WS | MV_TELA; registrarVoltaLonga(7380000); ms_ -= 4000; }
  }
  servidorWs = 0; as(27, 18, 33, 28); conectar(); wsEstavel();
  as(27, 18, 40, 13); registrar("Principal: %s", "BTC/BRL"); as(27, 18, 40, 36); registrar("configuração salva (gravação %lu)", 97UL);
  char b[200]; int linhas = 0;
  logAnel.percorrerLinhas(b, sizeof b, [&](char* p, size_t k) { uint32_t v; bool q = carimboLer(p, v); char h[24]; carimboTxt(v, q, h, sizeof h);
    printf("  [%s] %.*s", h, (int)(k - TAM_CARIMBO), p + TAM_CARIMBO); linhas++; });
  printf("  %d linhas, %u B de 1.536\n", linhas, (unsigned)logAnel.n);
  confere(logAnel.n < 765, "o mesmo período ocupa menos da metade");
  printf("\n%s (%d falha(s))\n", falhas ? "FALHOU" : "TUDO OK", falhas);
  return falhas != 0;
}
