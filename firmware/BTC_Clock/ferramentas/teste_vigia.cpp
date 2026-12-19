// 0.8.6: vigia (30 min sem dados da Binance) com o relógio ligado por muito tempo. Até a 0.8.5 ela reiniciava
// aos 24,8 dias (2^31 ms) com as cotações chegando, se o Wi-Fi não tivesse caído nenhuma vez.
// Uso: py extrair_vigia.py ; g++ -std=c++17 teste_vigia.cpp -o teste_vigia ; ./teste_vigia
#include <stdint.h>
#include <stdio.h>
static uint32_t T;
static uint32_t millis() { return T; }
static bool modoAP = false, wifiTestando = false, temDado = false, reiniciou = false;
static uint32_t ultimoOkMs = 0;
#define WL_CONNECTED 3
static struct { int s = WL_CONNECTED; int status() { return s; } } WiFi;
#define registrar(...)
enum { MR_VIGIA };
static void reiniciarPor(int) { reiniciou = true; }
#include "_vigia.h"
static int falhas = 0;
static void ok(bool c, const char* m) { printf("  %-70s %s\n", m, c ? "ok" : "FALHOU"); if (!c) falhas++; }
static const uint64_t DIA = 86400000ull;
int main() {
  uint64_t t = 5000; double em = 0;
  for (temDado = true; t < 120 * DIA && !reiniciou; t += 10000) { T = (uint32_t)t; ultimoOkMs = T; vigia(); em = t / (double)DIA; }
  printf("    (%.1f dias simulados)\n", em);
  ok(!reiniciou, "120 dias com cotação a cada 10 s e Wi-Fi sem cair: não reinicia");
  uint64_t t0 = t; reiniciou = false;
  for (; !reiniciou && t < t0 + DIA; t += 1000) { T = (uint32_t)t; vigia(); }
  double min = (t - t0) / 60000.0;
  ok(reiniciou && min > 29 && min < 31, "depois disso, sem dados: reinicia em 30 min");
  reiniciou = false; WiFi.s = 0; T = (uint32_t)t; vigia(); WiFi.s = WL_CONNECTED; t0 = t;
  for (; !reiniciou && t < t0 + DIA; t += 1000) { T = (uint32_t)t; vigia(); }
  min = (t - t0) / 60000.0;
  ok(reiniciou && min > 29 && min < 31, "a queda do Wi-Fi recomeça a contagem");
  if (falhas) { printf("%d FALHA(S)\n", falhas); return 1; }
  printf("todos os testes passaram\n");
  return 0;
}
