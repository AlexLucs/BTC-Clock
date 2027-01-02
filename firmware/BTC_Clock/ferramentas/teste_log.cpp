// 0.6.4: teste da hora certa no log, da hora do mínimo de memória, das durações e do texto da proteção de tela.
// Uso: py extrair_log.py ; g++ -std=c++17 teste_log.cpp -o teste_log ; ./teste_log
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cstdarg>
#include <ctime>
#include <string>
#include <cstdlib>
#define PSTR(s) (s)
#define PGM_P const char*
#define snprintf_P snprintf
#define vsnprintf_P vsnprintf
#define time(x) horaPc()
static bool ntpOk = false;
static uint32_t ms_ = 0, parede = 0; static int protPasso = -1; static bool protLiga = true; static uint32_t protProximaMs = 0;
static uint32_t millis() { return ms_; }
static time_t horaPc() { return (time_t)parede; }   // função: "parede" também é parâmetro no .ino
static uint32_t agoraParede() { return parede; }
#include "../anel.h"
static AnelTexto<1536> logAnel;
static std::string saida, prot;
struct { void sendContent(const char* p, size_t k) { saida.append(p, k); } } server;
static void webEnviar(const char* p, size_t k) { saida.append(p, k); }   // 0.7.9: o .ino envia por webEnviar desde a 0.7.5
struct { void textoP(const char*, const char* v) { prot = v; } void fmt(const char*, const char* f, long v) { char b[64]; snprintf(b, 64, f, v); prot = b; } } j;
static uint32_t desde(uint32_t marca) { uint32_t d = millis() - marca; return d > 0xFFFFFC17UL ? 0 : d; }

#include "_log.h"

static int f = 0;
#define OK(c, m) do { if (!(c)) { printf("FALHOU: %s\n", m); f++; } } while (0)
int main() {
  setenv("TZ", "<-03>3", 1); tzset();
  char b[32];
  duracao(56910, b, sizeof b); OK(!strcmp(b, "15 h 48 min"), b);
  duracao(4901, b, sizeof b); OK(!strcmp(b, "1 h 21 min"), b);
  duracao(45, b, sizeof b); OK(!strcmp(b, "45 s"), b);
  // log: partida às 27/11 10:04:13 local (13:04:13 UTC); linhas aos 5 s e 9 s, NTP aos 9 s
  uint32_t boot = 1795784653;  // 27/11/2026 13:04:13 UTC
  ms_ = 5000; registrarP("BTC Clock %s, partida %d", "0.6.4", 3);
  ms_ = 10000; registrarP("IP %s", "192.168.0.50");   // aos 10 s: o 10 (\\n) não pode partir a linha
  ms_ = 100000; saida.clear(); apiLogCorpo();
  OK(saida == "[+5s] BTC Clock 0.6.4, partida 3\n[+10s] IP 192.168.0.50\n", "sem NTP mantém +5s");
  ntpOk = true; parede = boot + 100; registrarP("ação");
  saida.clear(); apiLogCorpo(); printf("%s", saida.c_str());
  OK(saida == "[27/11 10:04:18] BTC Clock 0.6.4, partida 3\n[27/11 10:04:23] IP 192.168.0.50\n[27/11 10:05:53] ação\n", "+5s vira hora certa");
  ms_ = 2000; saida.clear(); apiLogCorpo();   // contador do tempo ligado deu a volta: posterior ao tempo ligado
  OK(saida.find("[+5s] BTC") == 0 && saida.find("[27/11 10:05:53] ação\n") != std::string::npos, "posterior ao tempo ligado intacto");
  // texto comprido: cortado sem partir acento, numa linha só, com a hora no começo
  logAnel = {}; std::string longo; for (int i = 0; i < 100; i++) longo += "é";
  registrarP("%s", longo.c_str()); registrarP("x%s", longo.c_str()); saida.clear(); apiLogCorpo();
  size_t q1 = saida.find('\n');
  OK(q1 == 17 + 132 && saida.size() == 2 * 17 + 132 + 131 + 2 && saida.compare(q1 + 1, 18, "[27/11 10:05:53] x") == 0, "texto comprido");
  ms_ = 100000;
  // horaEvento: evento antes do NTP (t=0) com marca aos 5 s
  parede = 0; horaEvento(0, 5001, b, sizeof b); OK(!strcmp(b, "+5s"), b);
  parede = boot + 100; horaEvento(0, 5001, b, sizeof b); OK(!strcmp(b, "27/11 10:04"), b);
  horaEvento(boot + 3600, 1, b, sizeof b); OK(!strcmp(b, "27/11 11:04"), b);
  // proteção
  ms_ = 1000; protProximaMs = 1000 + 166UL * 60000 - 5000; protecaoTxt(); OK(prot == "Próxima passada em 166 min.", prot.c_str());
  protProximaMs = 1000 + 30000; protecaoTxt(); OK(prot == "Próxima passada em menos de 1 min.", prot.c_str());
  protProximaMs = 1000 + 60000; protecaoTxt(); OK(prot == "Próxima passada em 1 min.", prot.c_str());
  protProximaMs = 1000 + 60001; protecaoTxt(); OK(prot == "Próxima passada em 2 min.", prot.c_str());
  protPasso = 3; protecaoTxt(); OK(prot == "Passada em andamento.", prot.c_str());
  printf(f ? "%d falha(s)\n" : "todos os testes passaram\n", f); return f != 0;
}
