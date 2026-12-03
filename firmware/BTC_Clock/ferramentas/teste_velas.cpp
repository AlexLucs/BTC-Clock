// Teste do leitor do histórico de velas (REST /api/v3/klines) e do quadro de vela do stream.
// Os trechos vêm do próprio BTC_Clock.ino: rode antes  py extrair_trechos.py  (gera _extraido.h).
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <string>
#include <math.h>
#include "../tela.h"
#define PSTR(x) (x)                     // no PC não há flash separada
#define snprintf_P snprintf

#include "_extraido.h"

static int falhas = 0;
#define CONFERE(c, m) do { if (!(c)) { printf("FALHOU: %s\n", m); falhas++; } } while (0)

int main() {
  // formato real da Binance: 12 campos por vela, preços em texto, horários em ms
  std::string js = "[";
  for (int i = 0; i < 24; i++) {
    char v[300];
    snprintf(v, sizeof v, "%s[%llu,\"%d.00000000\",\"%d.50000000\",\"%d.25000000\",\"%d.75000000\",\"0.12345000\",%llu,\"45678.90\",%d,\"0.05\",\"18000.1\",\"0\"]",
             i ? "," : "", 1795370400000ULL + i * 3600000ULL, 370000 + i, 371000 + i, 369000 + i, 370500 + i,
             1795370400000ULL + i * 3600000ULL + 3599999ULL, 100 + i);
    js += v;
  }
  js += "]";
  for (int modo = 0; modo < 3; modo++) {
    Vela destino[42];
    LeitorVelas L; memset(&L, 0, sizeof L); L.destino = destino; L.max = 24; L.seg = 3600;
    srand(modo + 1);
    size_t i = 0;
    while (i < js.size()) {
      size_t k = modo == 0 ? js.size() : modo == 1 ? 1 : 1 + rand() % 128;
      if (i + k > js.size()) k = js.size() - i;
      aoCorpoVelas(js.data() + i, k, &L); i += k;
    }
    CONFERE(L.n == 24, "24 velas");
    CONFERE(destino[0].t == 1795370400 && destino[23].t == 1795370400 + 23 * 3600, "horários em segundos");
    CONFERE(destino[5].o == 370005.0f && destino[5].h == 371005.5f && destino[5].l == 369005.25f && destino[5].c == 370505.75f, "o/h/l/c");
  }
  // limite: mais velas que o espaço
  { Vela d[10]; LeitorVelas L; memset(&L, 0, sizeof L); L.destino = d; L.max = 10; L.seg = 3600;
    aoCorpoVelas(js.data(), js.size(), &L); CONFERE(L.n == 10 && d[9].t == 1795370400 + 23 * 3600, "guarda as 10 mais recentes"); }
  // resposta de erro da Binance (objeto, não lista) não gera velas
  { Vela d[10]; LeitorVelas L; memset(&L, 0, sizeof L); L.destino = d; L.max = 10; L.seg = 3600;
    const char* e = "{\"code\":-1121,\"msg\":\"Invalid symbol.\"}"; aoCorpoVelas(e, strlen(e), &L); CONFERE(L.n == 0, "erro sem velas"); }

  // agrupamento: velas de 5 min em velas de 20 min (6 h), histórico e stream
  { srand(7);
    const int NB = 18 * 4 + 3;              // o que o firmware pede (n*mult + mult-1)
    struct B { uint32_t t; float o, h, l, c; } base[NB];
    uint32_t t0 = 1795400000 - 1795400000 % 300 + 600;   // começa no meio de uma vela de 20 min
    float p = 370000;
    for (int i = 0; i < NB; i++) {
      float o = p, c = p + (rand() % 2001 - 1000);
      float h = (o > c ? o : c) + rand() % 500, l = (o < c ? o : c) - rand() % 500;
      base[i] = {t0 + i * 300u, o, h, l, c}; p = c;
    }
    std::string js = "[";
    for (int i = 0; i < NB; i++) {
      char v[200];
      snprintf(v, sizeof v, "%s[%llu,\"%.2f\",\"%.2f\",\"%.2f\",\"%.2f\",\"1\",0,\"1\",1,\"1\",\"1\",\"0\"]", i ? "," : "",
               (unsigned long long)base[i].t * 1000, base[i].o, base[i].h, base[i].l, base[i].c);
      js += v;
    }
    js += "]";
    Vela d[24]; LeitorVelas L; memset(&L, 0, sizeof L); L.destino = d; L.max = 18; L.seg = 1200;
    aoCorpoVelas(js.data(), js.size(), &L);
    CONFERE(L.n == 18, "18 velas de 20 min");
    bool ok = true;
    for (int k = 0; k < L.n; k++) {         // confere cada vela agrupada contra o cálculo direto
      float o = 0, h = 0, l = 3.4e38f, c = 0; bool primeiro = true;
      for (int i = 0; i < NB; i++) if (base[i].t - base[i].t % 1200 == d[k].t) {
        if (primeiro) { o = base[i].o; primeiro = false; }
        if (base[i].h > h) h = base[i].h; if (base[i].l < l) l = base[i].l; c = base[i].c; }
      if (d[k].t % 1200 || d[k].o != o || d[k].h != h || d[k].l != l || d[k].c != c) ok = false;
    }
    CONFERE(ok, "o/h/l/c agrupados");
    CONFERE(d[17].t == (base[NB - 1].t - base[NB - 1].t % 1200), "última vela é a em curso");
    // stream: a base em curso chega várias vezes, depois começa a próxima base e a próxima vela
    uint8_t n = L.n; Acumulo a = L.acum;
    Vela u = d[n - 1];
    uint32_t tb = base[NB - 1].t;           // base em curso (repetida pelo stream)
    acumular(d, n, 18, 1200, a, Vela{tb, base[NB - 1].o, base[NB - 1].h + 900, base[NB - 1].l, 371111});
    CONFERE(n == 18 && d[17].h == (base[NB - 1].h + 900 > u.h ? base[NB - 1].h + 900 : u.h) && d[17].c == 371111, "stream sobe a máxima");
    acumular(d, n, 18, 1200, a, Vela{tb, base[NB - 1].o, base[NB - 1].h, base[NB - 1].l, 371000});
    // a mesma base voltando com máxima menor: a máxima agrupada volta ao que as bases fechadas tinham
    CONFERE(d[17].h == (u.h), "base repetida não acumula");
    uint32_t tprox = tb - tb % 1200 + 1200;  // próxima vela agrupada
    acumular(d, n, 18, 1200, a, Vela{tprox, 371000, 371500, 370800, 371200});
    CONFERE(n == 18 && d[17].t == tprox && d[16].t == tb - tb % 1200 && d[17].o == 371000, "nova vela empurra a mais antiga");
    acumular(d, n, 18, 1200, a, Vela{tprox + 300, 371200, 371300, 370500, 371250});
    CONFERE(d[17].h == 371500 && d[17].l == 370500 && d[17].c == 371250 && d[17].o == 371000, "segunda base na mesma vela");
    acumular(d, n, 18, 1200, a, Vela{tprox, 1, 1, 1, 1});
    CONFERE(d[17].c == 371250, "base antiga atrasada é ignorada");
  }

  // histórico em páginas: servidor simulado de velas de 5 min; 6 h = 18 velas de 20 min
  { struct Serv { uint32_t agora; int pedidos; size_t maior; } sv;
    static Serv* S; S = &sv;
    auto base = [](uint32_t t) { double p = 370000 + (t / 300 % 97) * 13.0; return Vela{t, (float)p, (float)(p + 50), (float)(p - 40), (float)(p + 7)}; };
    static decltype(base)* B; B = &base;
    PedirVelas pedir = [](const char* caminho, LeitorVelas& L) -> bool {
      S->pedidos++;
      const char* st = strstr(caminho, "startTime="); const char* li = strstr(caminho, "limit=");
      unsigned lim = (unsigned)atoi(li + 6);
      uint32_t atual = S->agora - S->agora % 300;            // vela em curso no servidor
      uint32_t t = st ? (uint32_t)(strtoull(st + 10, nullptr, 10) / 1000) : atual - (lim - 1) * 300;
      t = (t + 299) / 300 * 300;
      std::string js = "[";
      for (unsigned k = 0; k < lim && t <= atual; k++, t += 300) {
        Vela v = (*B)(t); char b[160];
        snprintf(b, sizeof b, "%s[%llu,\"%.2f\",\"%.2f\",\"%.2f\",\"%.2f\",\"1\",0,\"1\",1,\"1\",\"1\",\"0\"]", k ? "," : "",
                 (unsigned long long)t * 1000, v.o, v.h, v.l, v.c);
        js += b;
      }
      js += "]";
      if (js.size() > S->maior) S->maior = js.size();
      for (size_t i = 0; i < js.size(); i += 37) aoCorpoVelas(js.data() + i, js.size() - i < 37 ? js.size() - i : 37, &L);
      return true;
    };
    auto confereAgrupado = [&](Vela* d, uint8_t n, uint32_t agoraServ, const char* nome) {
      bool ok = n == 18;
      uint32_t ultima = agoraServ - agoraServ % 1200;
      for (int k = 0; k < n && ok; k++) {
        uint32_t tb = ultima - (uint32_t)(n - 1 - k) * 1200;
        float h = 0, l = 3.4e38f, o = 0, c = 0; bool pri = true;
        for (uint32_t t = tb; t < tb + 1200 && t <= agoraServ - agoraServ % 300; t += 300) {
          Vela v = base(t); if (pri) { o = v.o; pri = false; } if (v.h > h) h = v.h; if (v.l < l) l = v.l; c = v.c; }
        if (d[k].t != tb || d[k].o != o || d[k].h != h || d[k].l != l || d[k].c != c) ok = false;
      }
      CONFERE(ok, nome);
    };
    uint32_t agoraServ = 1795456800 + 437;
    for (int caso = 0; caso < 4; caso++) {
      int32_t desvio = caso == 1 ? -600 : caso == 2 ? 90 : 0;   // relógio do aparelho atrasado / adiantado
      bool comHora = caso != 3;
      Vela d[24]; LeitorVelas L; memset(&L, 0, sizeof L); L.destino = d; L.max = 18; L.seg = 1200;
      sv = {agoraServ, 0, 0};
      bool ok = historicoPaginado("BTCBRL", "5m", 300, 18 * 4 + 3, (uint32_t)(agoraServ + desvio), comHora, L, pedir);
      char m[96];
      snprintf(m, sizeof m, "paginado caso %d: %d pedidos, maior resposta %zu B", caso, sv.pedidos, sv.maior);
      printf("  %s\n", m);
      CONFERE(ok, m);
      confereAgrupado(d, L.n, agoraServ, m);
      if (comHora) CONFERE(sv.maior < 3200, "cada página com menos de 3,2 KB");
    }
  }

  // 0.6.0: períodos sem agrupar (1 h = 20 de 3 min, 6 h = 24 de 15 min, 12 h = 24 de 30 min, 1 d, 5 d)
  { struct Serv2 { uint32_t agora, passo; int pedidos; } sv2;
    static Serv2* S2; S2 = &sv2;
    PedirVelas pedir2 = [](const char* caminho, LeitorVelas& L) -> bool {
      S2->pedidos++;
      const char* st = strstr(caminho, "startTime="); const char* li = strstr(caminho, "limit=");
      unsigned lim = (unsigned)atoi(li + 6), ps = S2->passo;
      uint32_t atual = S2->agora - S2->agora % ps;
      uint32_t t = st ? (uint32_t)(strtoull(st + 10, nullptr, 10) / 1000) : atual - (lim - 1) * ps;
      t = (t + ps - 1) / ps * ps;
      std::string js = "[";
      for (unsigned k = 0; k < lim && t <= atual; k++, t += ps) {
        char b[160]; float pr = 370000 + (t / ps % 89) * 11.0f;
        snprintf(b, sizeof b, "%s[%llu,\"%.2f\",\"%.2f\",\"%.2f\",\"%.2f\",\"1\",0,\"1\",1,\"1\",\"1\",\"0\"]", k ? "," : "",
                 (unsigned long long)t * 1000, pr, pr + 30, pr - 20, pr + 5);
        js += b;
      }
      js += "]";
      for (size_t i = 0; i < js.size(); i += 41) aoCorpoVelas(js.data() + i, js.size() - i < 41 ? js.size() - i : 41, &L);
      return true;
    };
    struct P { const char* iv; uint32_t seg; uint8_t n; int pedidos; } ps[] = {
      {"3m", 180, 20, 2}, {"15m", 900, 24, 2}, {"30m", 1800, 24, 2}, {"1h", 3600, 24, 2}, {"5m", 300, 24, 2}, {"4h", 14400, 18, 2}, {"8h", 28800, 21, 2}};
    for (auto& pr : ps) {
      sv2 = {1795456800 + 437, pr.seg, 0};
      Vela d[24]; LeitorVelas L; memset(&L, 0, sizeof L); L.destino = d; L.max = pr.n; L.seg = pr.seg;
      bool ok = historicoPaginado("BTCBRL", pr.iv, pr.seg, pr.n, sv2.agora, true, L, pedir2);
      uint32_t ultima = sv2.agora - sv2.agora % pr.seg;
      bool certo = ok && L.n == pr.n && d[pr.n - 1].t == ultima && d[0].t == ultima - (uint32_t)(pr.n - 1) * pr.seg;
      char m[96]; snprintf(m, sizeof m, "%s: %u velas em %d pedidos", pr.iv, L.n, sv2.pedidos);
      printf("  %s\n", m);
      CONFERE(certo && sv2.pedidos == pr.pedidos, m);
    }
  }

  // leitor de números próprio (substitui strtod/strtof), comparado com o strtod
  { const char* casos[] = {"0", "0.00000000", "512345.67000000", "366010.00", "-1.5", "+2.25", "0.12345000",
                            "1795453200000", "99999999.99999999", "7", "123456789012345678901234", "-0.004", "1.", ".5"};
    for (const char* t : casos) {
      const char* fim; double a = lerNumero(t, &fim), b = strtod(t, nullptr);
      char m[80]; snprintf(m, sizeof m, "lerNumero(%s) = %.10g, strtod = %.10g", t, a, b);
      CONFERE(fabs(a - b) <= fabs(b) * 1e-15 && *fim == 0, m);
    }
    const char* fim; lerNumero("abc", &fim); CONFERE(*fim == 'a', "sem dígitos: fim no início");
    lerNumero("12,5", &fim); CONFERE(*fim == ',', "para na vírgula");
    CONFERE((float)lerNumero("370005.25", nullptr) == 370005.25f, "float exato");
  }

  // quadro de vela do stream combinado (formato da documentação da Binance)
  const char* q = "{\"stream\":\"btcbrl@kline_1h\",\"data\":{\"e\":\"kline\",\"E\":1795456815721,\"s\":\"BTCBRL\",\"k\":{\"t\":1795453200000,\"T\":1795456799999,\"s\":\"BTCBRL\",\"i\":\"1h\",\"f\":1,\"L\":2,\"o\":\"366010.00\",\"c\":\"365839.00\",\"h\":\"366500.00\",\"l\":\"365100.00\",\"v\":\"1.2\",\"n\":30,\"x\":false,\"q\":\"440000.0\",\"V\":\"0.5\",\"Q\":\"180000.0\",\"B\":\"0\"}}}";
  const char* k = strstr(q, "\"k\":{");
  double o, h, l, c;
  CONFERE(k && strstr(k, "\"i\":\"1h\""), "intervalo");
  CONFERE(campoNumero(k, "o", o) && o == 366010.0, "o");
  CONFERE(campoNumero(k, "h", h) && h == 366500.0, "h");
  CONFERE(campoNumero(k, "l", l) && l == 365100.0, "l");
  CONFERE(campoNumero(k, "c", c) && c == 365839.0, "c");
  const char* pt = strstr(k, "\"t\":");
  CONFERE(pt && (uint32_t)(lerNumero(pt + 4, nullptr) / 1000) == 1795453200UL, "t");
  // miniTicker do stream combinado
  const char* m = "{\"stream\":\"btcbrl@miniTicker\",\"data\":{\"e\":\"24hrMiniTicker\",\"E\":1,\"s\":\"BTCBRL\",\"c\":\"365839.00\",\"o\":\"372000.00\",\"h\":\"373000.00\",\"l\":\"364000.00\",\"v\":\"10\",\"q\":\"3600000\"}}";
  CONFERE(!strstr(m, "\"e\":\"kline\"") && strstr(m, "\"24hrMiniTicker\""), "tipo do miniTicker");
  CONFERE(campoNumero(m, "c", c) && c == 365839.0 && campoNumero(m, "o", o) && o == 372000.0, "miniTicker c/o");
  printf(falhas ? "%d falha(s)\n" : "todos os testes passaram\n", falhas);
  return falhas != 0;
}
