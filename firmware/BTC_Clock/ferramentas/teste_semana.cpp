// Falta de energia (a semana da verificação e o aviso de versão nova voltam da configuração salva) e janela da
// instalação automática (02:00 a 05:00, uma tentativa por dia).
// Uso: py extrair_semana.py ; g++ -std=c++17 -I.. teste_semana.cpp -o teste_semana ; ./teste_semana
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#define PSTR(s) (s)
#define snprintf_P snprintf
#define FW_VERSAO "0.8.8"
#define registrar(...) (void)0
static uint32_t ms_ = 1000, parede = 0;
static uint32_t millis() { return ms_; }
static uint32_t agoraParede() { return parede; }
static uint32_t desde(uint32_t m) { uint32_t d = ms_ - m; return d > 0xFFFFFC17UL ? 0 : d; }
static time_t horaPc(void*) { return (time_t)parede; }
#define time(x) horaPc(x)
#define WL_CONNECTED 3
struct { int s = WL_CONNECTED; int status() { return s; } } WiFi;
struct ConfigDados { uint32_t atuVerifT; uint8_t atuVer[3]; };
static struct { char versao[12]; } atuM;
static uint32_t rtc[27];
static void rtcGravar(uint8_t i, uint32_t v) { rtc[i] = v; }
static size_t copiar(char* d, const char* s, size_t n) { return (size_t)snprintf(d, n, "%s", s); }
#define strlcpy copiar
static int versaoComparar(const char* a, const char* b) { int x[3], y[3]; sscanf(a, "%d.%d.%d", x, x + 1, x + 2); sscanf(b, "%d.%d.%d", y, y + 1, y + 2);
  for (int i = 0; i < 3; i++) if (x[i] != y[i]) return x[i] - y[i]; return 0; }
static bool atuLiga = true, atuAuto = false, atuCabe = false, atuPendente = false, atuVerificando = false, modoAP = false, wifiTestando = false, atuInstalarAuto = false;
static uint32_t atuUltimaT = 0, atuSalvoT = 0, atuFalhaMs = 0, atuAutoDia = 0, atuInstalarEm = 0; static uint8_t atuSalvoVer[3];
#include "_semana.h"

static int falhas = 0;
static void confere(bool c, const char* o) { printf("%s %s\n", c ? "OK    " : "FALHOU", o); if (!c) falhas++; }
static uint32_t hora(int mes, int d, int h, int m) { struct tm t = {}; t.tm_year = 127; t.tm_mon = mes - 1; t.tm_mday = d; t.tm_hour = h; t.tm_min = m; return (uint32_t)mktime(&t); }
static void semEnergia(const ConfigDados& d) {   // a RTC se perde; a configuração salva fica
  ms_ = 1000; memset(rtc, 0, sizeof rtc); atuUltimaT = atuAutoDia = atuInstalarEm = 0; atuEstado = AT_NUNCA; atuCabe = atuInstalarAuto = false; lerVerificacaoSalva(d); }

int main() {
  setenv("TZ", "<-03>3", 1); tzset();
  puts("-- falta de energia");
  ConfigDados d = {hora(1, 5, 20, 0), {0, 8, 8}};
  semEnergia(d); ms_ = 3600000;
  parede = hora(1, 9, 20, 0); confere(atuUltimaT == d.atuVerifT && rtc[5] == d.atuVerifT && !atuDevida(), "4 dias depois: a semana continua, nada a verificar");
  parede = hora(1, 12, 19, 59); confere(!atuDevida(), "1 min antes dos 7 dias: ainda não");
  parede = hora(1, 12, 20, 0); confere(atuDevida(), "7 dias da última: verifica");
  confere(atuEstado == AT_EM_DIA, "mesma versão: em dia");
  d.atuVer[2] = 9; semEnergia(d); confere(atuEstado == AT_NOVA && atuCabe && !strcmp(atuM.versao, "0.8.9"), "versão nova encontrada antes: o aviso volta na partida");
  d.atuVer[2] = 7; semEnergia(d); confere(atuEstado == AT_EM_DIA, "versão guardada mais velha: sem aviso");
  semEnergia({0, {0, 0, 0}}); parede = hora(1, 9, 20, 0); ms_ = 3600000; confere(atuEstado == AT_NUNCA && atuDevida(), "nunca verificou: verifica");

  puts("-- instalação automática");
  auto tenta = [](uint32_t t) { parede = t; ms_ += 31000; atuInstalarEm = 0; atuInstalarAuto = false; vigiarAutomatica(); return atuInstalarEm && atuInstalarAuto; };
  d.atuVer[2] = 9; semEnergia(d); atuAuto = false; confere(!tenta(hora(1, 10, 3, 0)), "desligada: não instala");
  atuAuto = true;
  confere(!tenta(hora(1, 10, 1, 59)) && !tenta(hora(1, 10, 5, 0)) && !tenta(hora(1, 10, 15, 0)), "fora de 02:00 a 05:00: não");
  confere(tenta(hora(1, 11, 2, 0)) && rtc[25] == atuAutoDia, "02:00: instala e guarda o dia na RTC");
  confere(!tenta(hora(1, 11, 2, 5)) && !tenta(hora(1, 11, 4, 59)), "mesma noite, depois de falhar: não repete");
  confere(tenta(hora(1, 12, 4, 59)), "noite seguinte: tenta de novo");
  atuCabe = false; confere(!tenta(hora(1, 13, 3, 0)), "não cabe na OTA: não"); atuCabe = true;
  WiFi.s = 0; confere(!tenta(hora(1, 13, 3, 0)), "sem Wi-Fi: não"); WiFi.s = WL_CONNECTED;
  atuEstado = AT_EM_DIA; confere(!tenta(hora(1, 13, 3, 0)), "em dia: não");
  printf("\n%s (%d falha(s))\n", falhas ? "FALHOU" : "TUDO OK", falhas);
  return falhas != 0;
}
