// Desenho da tela Principal. ESPELHO de btc_tela.py (render, cabecalho,
// draw_variacao, draw_preco, draw_composto, draw_ink, fit_box): posições, cores e
// regras de encaixe vêm de lá. Mudou o btc_tela.py → mudar aqui e regenerar as fontes.
//
// Diferenças conhecidas (aceitas):
//  - tamanhos de fonte numa escala fixa (fontes.h), não o tamanho exato;
//  - sem kerning e posições inteiras (o Pillow usa kerning e subpixel);
//  - transparência dos glifos em 16 níveis (o Pillow usa 256).
#include "tela.h"
#include "fontes.h"
#include <string.h>
#include <stdio.h>
#include <math.h>

#ifdef ARDUINO
#define LER8(p) pgm_read_byte(p)
static void lerGlifo(GlifoDef& g, const GlifoDef* p) { memcpy_P(&g, p, sizeof g); }
#else
#define LER8(p) (*(const uint8_t*)(p))
static void lerGlifo(GlifoDef& g, const GlifoDef* p) { memcpy(&g, p, sizeof g); }
#endif

static const int W = 240;

struct Cor { uint8_t r, g, b; };
static const Cor BG     = {12, 14, 20};
static const Cor PANEL  = {24, 28, 38};
static const Cor TEXT   = {240, 242, 246};
static const Cor MUTED  = {130, 138, 156};
static const Cor GREEN  = {34, 197, 94};
static const Cor RED    = {239, 68, 68};
static const Cor ORANGE = {247, 147, 26};
static const Cor AMBER  = {245, 158, 11};

static uint16_t c565(Cor c) { return (uint16_t)(((c.r & 0xF8) << 8) | ((c.g & 0xFC) << 3) | (c.b >> 3)); }

// ---------------------------------------------------------------------------
// Texto: UTF-8, medidas e glifos
// ---------------------------------------------------------------------------
static const char* proximoCodigo(const char* s, uint16_t& cod) {
  uint8_t c = (uint8_t)*s;
  if (c < 0x80) { cod = c; return s + 1; }
  if ((c & 0xE0) == 0xC0 && s[1]) { cod = (uint16_t)(((c & 0x1F) << 6) | (s[1] & 0x3F)); return s + 2; }
  if ((c & 0xF0) == 0xE0 && s[1] && s[2]) {
    cod = (uint16_t)(((c & 0x0F) << 12) | ((s[1] & 0x3F) << 6) | (s[2] & 0x3F));
    return s + 3;
  }
  cod = '?';
  return s + 1;
}

static bool acharGlifoFonte(const Face* f, uint16_t cod, GlifoDef& g) {   // como gravado (face de origem)
  for (uint8_t i = 0; i < f->n; i++) {     // poucos glifos por face: busca linear
    lerGlifo(g, &f->g[i]);
    if (g.cod == cod) return true;
  }
  return false;
}

// 0.7.8: faces derivadas. Uma face com esc > 0 usa os glifos de outra na escala ESCALAS[esc] = num/den;
// a tinta é reduzida (ou ampliada) por média de área na hora do desenho, linha a linha (desenharRegiao).
// O bitmap de destino começa em floor(x * num / den); a sobra fica guardada em 1/8 px (ox, oy).
static inline int pisoDiv(int a, int b) { return a >= 0 ? a / b : -((-a + b - 1) / b); }
static inline int tetoDiv(int a, int b) { return -pisoDiv(-a, b); }
static void escalaDe(uint8_t esc, int& num, int& den) { num = LER8(&ESCALAS[esc][0]); den = LER8(&ESCALAS[esc][1]); }
// dimensão de destino a partir da de origem (n px) e da sobra o (1/8 px de origem)
static inline int dimEscala(int n, int o, int num, int den) { return tetoDiv((n * 8 + o) * num, 8 * den); }

static bool acharGlifo(const Face* f, uint16_t cod, GlifoDef& g) {
  if (!acharGlifoFonte(f, cod, g)) return false;
  if (f->esc) {
    int num, den; escalaDe(f->esc, num, den);
    int x0 = pisoDiv(g.x * num, den), y0 = pisoDiv(g.y * num, den);
    int x1 = tetoDiv((g.x + g.w) * num, den), y1 = tetoDiv((g.y + g.h) * num, den);
    g.x = (int8_t)x0; g.y = (int8_t)y0;
    g.w = g.w ? (uint8_t)(x1 - x0) : 0; g.h = g.h ? (uint8_t)(y1 - y0) : 0;
    g.av16 = (uint16_t)((g.av16 * num + den / 2) / den);
  }
  return true;
}

struct Tinta { float esq, dir; int topo, base; bool vazio; };   // em relação à origem (linha de base)

static float larguraTexto(const Face* f, const char* s) {     // getlength
  float x = 0;
  GlifoDef g;
  while (*s) {
    uint16_t c; s = proximoCodigo(s, c);
    if (acharGlifo(f, c, g)) x += g.av16 / 16.0f;
  }
  return x;
}

static Tinta tintaTexto(const Face* f, const char* s) {       // getbbox(anchor="ls")
  Tinta t = {0, 0, 0, 0, true};
  float x = 0;
  GlifoDef g;
  while (*s) {
    uint16_t c; s = proximoCodigo(s, c);
    if (!acharGlifo(f, c, g)) continue;
    if (g.w && g.h) {
      float e = x + g.x, d = x + g.x + g.w;
      int tp = g.y, bs = g.y + g.h;
      if (t.vazio) { t.esq = e; t.dir = d; t.topo = tp; t.base = bs; t.vazio = false; }
      else {
        if (e < t.esq) t.esq = e;
        if (d > t.dir) t.dir = d;
        if (tp < t.topo) t.topo = tp;
        if (bs > t.base) t.base = bs;
      }
    }
    x += g.av16 / 16.0f;
  }
  return t;
}

// ---------------------------------------------------------------------------
// Cena: fundo + glifos posicionados; desenhada por linhas, região a região
// ---------------------------------------------------------------------------
// Glifo posicionado, com o estado da leitura dos dados comprimidos (desenho por linhas)
struct Colocado {
  const uint8_t* dados;
  uint16_t n;            // próximo nibble a ler (a partir de dados; 0.7.6)
  int16_t x, y;
  int16_t prox;          // próxima linha do glifo a decodificar
  uint16_t resta;        // pixels restantes da sequência atual
  uint8_t w, h, a;       // a: alfa da sequência atual; w, h: do bitmap gravado (de origem, se escalado)
  uint8_t ci;            // cor: índice na paleta da cena (bits 0-3); 0.7.8: escala (bits 4-7, 0 = nenhuma)
  uint8_t o;             // 0.7.8: sobra da escala em 1/8 px de origem: x nos bits 0-3, y nos 4-7
};                       // 20 B por glifo (o campo o ocupa o enchimento que já existia)

#define MAX_COLOCADOS 80   // Principal ~45; Gráfico ~75 (topo, período, máx/mín, 4 horários)
static Colocado cena[MAX_COLOCADOS];
static uint8_t  nCena = 0;
#define MAX_CORES 16                        // cores de texto distintas numa cena (usa ~6)
static Cor     paleta[MAX_CORES];
static uint8_t nCores = 0;

static uint8_t indiceCor(Cor c) {
  for (uint8_t i = 0; i < nCores; i++)
    if (paleta[i].r == c.r && paleta[i].g == c.g && paleta[i].b == c.b) return i;
  if (nCores < MAX_CORES) { paleta[nCores] = c; return nCores++; }
  return 0;
}

struct Fundo {
  bool painel, linhaRodape;      // painel da variação e linha acima do rodapé (tela Principal)
  Cor  painelFundo, painelBorda;
  bool logo;
  float logoCx, logoCy, logoR;   // círculo laranja do logo
  bool logoSuave;                // borda suavizada (logo grande da partida); o pequeno segue o PIL
};
static Fundo fundo;

// Retângulos (velas, linhas do gráfico), pintados sobre o fundo e sob o texto
struct Retangulo { int16_t x, y, w, h; Cor cor; uint8_t tracejado; };   // tracejado: 0 ou período em px
#define MAX_RETANGULOS 52   // Gráfico: 2 por vela (até MAX_VELAS = 24) + 3 linhas
static Retangulo rets[MAX_RETANGULOS];
static uint8_t nRets = 0;

static void retangulo(int x, int y, int w, int h, Cor cor, uint8_t tracejado = 0) {
  if (w <= 0 || h <= 0 || nRets >= MAX_RETANGULOS) return;
  Retangulo& r = rets[nRets++];
  r.x = (int16_t)x; r.y = (int16_t)y; r.w = (int16_t)w; r.h = (int16_t)h; r.cor = cor; r.tracejado = tracejado;
}

static float colocarTexto(const Face* f, const char* s, float x, float baseY, Cor cor) {
  GlifoDef g, o;
  int by = (int)floorf(baseY + 0.5f);
  while (*s) {
    uint16_t c; s = proximoCodigo(s, c);
    if (!acharGlifo(f, c, g)) continue;
    if (g.w && g.h && nCena < MAX_COLOCADOS) {   // a tela usa ~45 (cabeçalho 8, painel ~16, preço ~9, rodapé ~19)
      Colocado& k = cena[nCena++];
      k.dados = f->d + g.ofs;
      k.x = (int16_t)floorf(x + g.x + 0.5f);
      k.y = (int16_t)(by + g.y);
      k.w = g.w; k.h = g.h; k.ci = indiceCor(cor); k.o = 0;
      if (f->esc) {                              // origem: bitmap gravado e a sobra até o início do destino
        acharGlifoFonte(f, c, o);
        int num, den; escalaDe(f->esc, num, den);
        int ox = ((o.x * num - g.x * den) * 8 + num / 2) / num, oy = ((o.y * num - g.y * den) * 8 + num / 2) / num;
        if (ox < 0) ox = 0; if (ox > 15) ox = 15; if (oy < 0) oy = 0; if (oy > 15) oy = 15;
        k.w = o.w; k.h = o.h; k.ci |= (uint8_t)(f->esc << 4); k.o = (uint8_t)(ox | (oy << 4));
      }
    }
    x += g.av16 / 16.0f;
  }
  return x;
}

// Painel do btc_tela.py: rounded_rectangle((3, 29, 237, 145), radius=12, width=2)
static const int PX0 = 3, PY0 = 29, PX1 = 237, PY1 = 145, PR = 12, PB = 2;

static bool dentroArredondado(int x, int y, int x0, int y0, int x1, int y1, int r) {
  if (x < x0 || x > x1 || y < y0 || y > y1) return false;
  int cx = x < x0 + r ? x0 + r : (x > x1 - r ? x1 - r : x);
  int cy = y < y0 + r ? y0 + r : (y > y1 - r ? y1 - r : y);
  int dx = x - cx, dy = y - cy;
  return dx * dx + dy * dy <= r * r;
}

static Cor corFundo(int x, int y) {
  if (fundo.painel && y >= PY0 && y <= PY1 && dentroArredondado(x, y, PX0, PY0, PX1, PY1, PR)) {
    if (dentroArredondado(x, y, PX0 + PB, PY0 + PB, PX1 - PB, PY1 - PB, PR - PB)) return fundo.painelFundo;
    return fundo.painelBorda;
  }
  if (fundo.linhaRodape && y == 207 && x >= 12 && x <= 228) return PANEL;   // linha acima do rodapé
  if (fundo.logo) {                                            // pequeno: ellipse((x0, 3, x0+22, 25))
    float dx = x + 0.5f - fundo.logoCx, dy = y + 0.5f - fundo.logoCy, r = fundo.logoR;
    if (dy > -r - 1 && dy < r + 1) {
      float d2 = dx * dx + dy * dy;
      if (!fundo.logoSuave) { if (d2 <= r * r) return ORANGE; }
      else if (d2 <= (r - 0.5f) * (r - 0.5f)) return ORANGE;
      else if (d2 < (r + 0.5f) * (r + 0.5f)) {                // borda: mistura pela cobertura
        float a = r + 0.5f - sqrtf(d2);
        Cor c = {(uint8_t)(BG.r + (ORANGE.r - BG.r) * a), (uint8_t)(BG.g + (ORANGE.g - BG.g) * a),
                 (uint8_t)(BG.b + (ORANGE.b - BG.b) * a)};
        return c;
      }
    }
  }
  return BG;
}

static uint16_t linha565[W];   // mistura feita direto em RGB565 (economiza 720 B de RAM)

typedef Colocado Leitor;

static inline uint8_t lerNibble(Leitor& L) {
  uint8_t b = LER8(L.dados + (L.n >> 1));
  return (L.n++ & 1) ? (b & 15) : (b >> 4);
}

// 0.7.6: alfa 0 ou 15 + comprimento-1 em grupos de 3 bits; outro alfa = 1 pixel (gerar_fontes.py)
static inline void lerSequencia(Leitor& L) {
  L.a = lerNibble(L);
  if (L.a != 0 && L.a != 15) { L.resta = 1; return; }
  uint16_t m = 0; uint8_t d = 0, v;
  do { v = lerNibble(L); m |= (uint16_t)(v & 7) << d; d += 3; } while (v & 8);
  L.resta = m + 1;
}

static void pularPixels(Leitor& L, uint32_t n) {
  while (n) {
    if (!L.resta) lerSequencia(L);
    uint32_t k = n < L.resta ? n : L.resta;
    L.resta -= k; n -= k;
  }
}

// 0.7.8: uma linha (yd, relativa ao topo do destino) de um glifo escalado, misturada em linha565.
// Linhas de origem lidas em sequência; a que também serve à próxima linha de destino é relida
// (estado do leitor guardado antes dela e restaurado depois), sem memória fixa por glifo.
static void misturar(int x, uint8_t a, const Cor& kc);
static void __attribute__((noinline)) linhaEscalada(Colocado& k, int yd) {
  int num, den; escalaDe(k.ci >> 4, num, den);
  const int32_t inv = (int32_t)den * 256 / num;                       // tamanho do pixel de destino (1/256 px de origem)
  const int ox = k.o & 15, oy = k.o >> 4;
  const int wd = dimEscala(k.w, ox, num, den);
  if (wd > 64) return;
  int32_t Y0 = (int32_t)yd * den * 256 / num - oy * 32, Y1 = Y0 + inv;
  int r0 = Y0 < 0 ? 0 : (int)(Y0 >> 8), r1 = (int)((Y1 - 1) >> 8);
  if (r1 >= k.h) r1 = k.h - 1;
  if (r0 > r1) return;
  if (k.prox > r0) { k.n = 0; k.resta = 0; k.a = 0; k.prox = 0; }   // só ao começar a região no meio do glifo
  if (k.prox < r0) { pularPixels(k, (uint32_t)(r0 - k.prox) * k.w); k.prox = (int16_t)r0; }
  uint32_t acc[64];
  memset(acc, 0, wd * sizeof acc[0]);
  uint8_t src[64];
  bool reler = (Y1 & 255) != 0 && r1 < k.h - 1;                      // a última linha serve à próxima linha de destino
  uint16_t sn = 0, sr = 0; uint8_t sa = 0;
  for (int r = r0; r <= r1; r++) {
    if (r == r1 && reler) { sn = k.n; sr = k.resta; sa = k.a; }
    for (int c = 0; c < k.w; c++) { if (!k.resta) lerSequencia(k); k.resta--; src[c < 64 ? c : 63] = k.a; }
    int32_t lo = Y0 > (int32_t)r * 256 ? Y0 : (int32_t)r * 256, hi = Y1 < (int32_t)(r + 1) * 256 ? Y1 : (int32_t)(r + 1) * 256;
    uint32_t wy = (uint32_t)(hi - lo);
    for (int j = 0; j < wd; j++) {
      int32_t X0 = (int32_t)j * den * 256 / num - ox * 32, X1 = X0 + inv;
      int c0 = X0 < 0 ? 0 : (int)(X0 >> 8), c1 = (int)((X1 - 1) >> 8);
      if (c1 >= k.w) c1 = k.w - 1;
      uint32_t soma = 0;
      for (int c = c0; c <= c1; c++) {
        if (!src[c]) continue;
        int32_t a0 = X0 > c * 256 ? X0 : c * 256, a1 = X1 < (c + 1) * 256 ? X1 : (c + 1) * 256;
        soma += (uint32_t)(a1 - a0) * src[c];
      }
      acc[j] += soma * wy >> 8;
    }
  }
  if (reler) { k.n = sn; k.resta = sr; k.a = sa; k.prox = (int16_t)r1; } else k.prox = (int16_t)(r1 + 1);
  const uint32_t area = (uint32_t)inv * inv >> 8;
  for (int j = 0; j < wd; j++) {
    uint32_t a = (acc[j] + area / 2) / area;
    if (a) misturar(k.x + j, (uint8_t)(a > 15 ? 15 : a), paleta[k.ci & 15]);
  }
}

static void misturar(int x, uint8_t a, const Cor& kc) {
  if (x < 0 || x >= W) return;
  uint16_t d = linha565[x];
  int r = d >> 11, g = (d >> 5) & 63, b = d & 31;
  r += ((kc.r >> 3) - r) * a / 15;
  g += ((kc.g >> 2) - g) * a / 15;
  b += ((kc.b >> 3) - b) * a / 15;
  linha565[x] = (uint16_t)((r << 11) | (g << 5) | b);
}

static void desenharRegiao(Saida& s, int y0, int y1) {
  for (uint8_t i = 0; i < nCena; i++) {
    cena[i].n = 0; cena[i].resta = 0; cena[i].a = 0; cena[i].prox = (cena[i].ci >> 4) ? 0 : cena[i].y;
  }
  s.inicio(0, y0, W, y1 - y0 + 1);
  for (int y = y0; y <= y1; y++) {
    for (int x = 0; x < W; x++) linha565[x] = c565(corFundo(x, y));
    for (uint8_t i = 0; i < nRets; i++) {
      const Retangulo& r = rets[i];
      if (y < r.y || y >= r.y + r.h) continue;
      uint16_t c = c565(r.cor);
      int x0 = r.x < 0 ? 0 : r.x, x1 = r.x + r.w > W ? W : r.x + r.w;
      for (int x = x0; x < x1; x++)
        if (!r.tracejado || ((x - r.x) / r.tracejado) % 2 == 0) linha565[x] = c;
    }
    for (uint8_t i = 0; i < nCena; i++) {
      Colocado& k = cena[i];
      if (k.ci >> 4) {                       // 0.7.8: glifo de face escalada
        int num, den; escalaDe(k.ci >> 4, num, den);
        if (y >= k.y && y < k.y + dimEscala(k.h, k.o >> 4, num, den)) linhaEscalada(k, y - k.y);
        continue;
      }
      if (y < k.y || y >= k.y + k.h) continue;
      const Cor& kc = paleta[k.ci];
      const int cr = kc.r >> 3, cg = kc.g >> 2, cb = kc.b >> 3;
      Leitor& L = cena[i];
      if (L.prox < y) { pularPixels(L, (uint32_t)(y - L.prox) * k.w); L.prox = y; }  // glifo começa acima da região
      for (int xx = 0; xx < k.w; xx++) {
        if (!L.resta) lerSequencia(L);
        L.resta--;
        uint8_t a = L.a;
        int x = k.x + xx;
        if (a == 0 || x < 0 || x >= W) continue;
        uint16_t d = linha565[x];
        int r = d >> 11, g = (d >> 5) & 63, b = d & 31;
        r += (cr - r) * a / 15;
        g += (cg - g) * a / 15;
        b += (cb - b) * a / 15;
        linha565[x] = (uint16_t)((r << 11) | (g << 5) | b);
      }
      L.prox = y + 1;
    }
    s.linha(linha565, W);
  }
  s.fim();
}

// ---------------------------------------------------------------------------
// Layout (btc_tela.py)
// ---------------------------------------------------------------------------
// draw_ink: tinta centralizada na vertical entre yTopo e yBase; alinhamento horizontal
enum Alinha { CENTRO, ESQUERDA };
static void modeloEstavel(const Face* f, const char* in, char* out, size_t cap);

static void textoTinta(const Face* f, const char* s, float x, int yTopo, int yBase, Cor cor, Alinha al,
                       bool estavel = false) {
  char m[40];
  if (estavel) modeloEstavel(f, s, m, sizeof m);   // posição pelo modelo: não anda quando os dígitos mudam
  Tinta t = tintaTexto(f, estavel ? m : s);
  if (t.vazio) return;
  float baseY = (yTopo + yBase) / 2.0f - (t.topo + t.base) / 2.0f;
  float x0 = al == CENTRO ? x - (t.esq + t.dir) / 2.0f : x - t.esq;
  colocarTexto(f, s, x0, baseY, cor);
}

// Tamanho estável (decisão do Leon, 23/11/2026): o encaixe mede um "modelo" do texto em
// que cada dígito vira o dígito mais largo da face e o "-" vira "+" (o mais largo dos
// dois). Assim o tamanho só muda quando muda a quantidade de dígitos, não a cada
// cotação (no btc_tela.py o tamanho é o exato de cada texto).
static void modeloEstavel(const Face* f, const char* in, char* out, size_t cap) {
  GlifoDef g;
  char largo = '0';
  uint16_t maior = 0;
  for (char c = '0'; c <= '9'; c++)
    if (acharGlifo(f, (uint8_t)c, g) && g.av16 > maior) { maior = g.av16; largo = c; }
  uint16_t mais = acharGlifo(f, '+', g) ? g.av16 : 0;
  uint16_t menos = acharGlifo(f, '-', g) ? g.av16 : 0;
  size_t o = 0;
  for (; *in && o + 1 < cap; in++) {
    char c = *in;
    if (c >= '0' && c <= '9') c = largo;
    else if ((c == '-' || c == '+') && mais && menos) c = mais >= menos ? '+' : '-';
    out[o++] = c;
  }
  out[o] = 0;
}

// fit_box: a maior face em que a tinta cabe em maxW x maxH (medida pelo modelo estável)
static const Face* encaixarFace(const Face* const* faces, uint8_t n, const char* s, int maxW, int maxH) {
  char m[40];
  for (uint8_t i = 0; i < n; i++) {
    modeloEstavel(faces[i], s, m, sizeof m);
    Tinta t = tintaTexto(faces[i], m);
    if (t.dir - t.esq <= maxW && t.base - t.topo <= maxH) return faces[i];
  }
  return faces[n - 1];
}

// draw_composto
enum PosParte { BASE, ALTO, MEIO };
struct Parte { const char* txt; bool principal; PosParte pos; };

static void composto(const ParFaces* pares, uint8_t nPares, const Parte* partes, uint8_t nPartes,
                     const float* espacos, int yTopo, int yBase, int maxW, Cor cor) {
  int ip = 0;
  for (uint8_t i = 0; i < nPartes; i++) if (partes[i].principal) ip = i;
  const ParFaces* par = &pares[nPares - 1];
  float somaEsp = 0;
  for (uint8_t i = 0; i + 1 < nPartes; i++) somaEsp += espacos[i];
  char m[24];
  for (uint8_t k = 0; k < nPares; k++) {                    // _tamanho_composto (modelo estável)
    float larg = somaEsp * pares[k].principal->tam;
    for (uint8_t i = 0; i < nPartes; i++) {
      const Face* f = partes[i].principal ? pares[k].principal : pares[k].menor;
      modeloEstavel(f, partes[i].txt, m, sizeof m);
      larg += larguraTexto(f, m);
    }
    modeloEstavel(pares[k].principal, partes[ip].txt, m, sizeof m);
    Tinta tp = tintaTexto(pares[k].principal, m);
    if (larg <= maxW && tp.base - tp.topo <= yBase - yTopo) { par = &pares[k]; break; }
  }
  float tam = par->principal->tam;
#ifdef TESTE_TAMANHOS
  printf("%s -> %d\n", partes[ip].txt, (int)tam);
#endif
  // Altura medida pelo modelo, não pela tinta real: os dígitos redondos (0, 3, 8, 9)
  // passam um pouco dos retos (1, 7) e o número subia ou descia 1 px a cada cotação.
  modeloEstavel(par->principal, partes[ip].txt, m, sizeof m);
  Tinta tp = tintaTexto(par->principal, m);
  float base = (yTopo + yBase) / 2.0f - (tp.topo + tp.base) / 2.0f;
  float larg = somaEsp * tam;
  for (uint8_t i = 0; i < nPartes; i++)
    larg += larguraTexto(partes[i].principal ? par->principal : par->menor, partes[i].txt);
  float x = (W - larg) / 2.0f;
  for (uint8_t i = 0; i < nPartes; i++) {
    const Face* f = partes[i].principal ? par->principal : par->menor;
    Tinta t = tintaTexto(f, partes[i].txt);
    float y = base;
    if (partes[i].pos == ALTO) y = base + tp.topo - t.topo;
    else if (partes[i].pos == MEIO) y = base + (tp.topo + tp.base) / 2.0f - (t.topo + t.base) / 2.0f;
    colocarTexto(f, partes[i].txt, x, y, cor);
    x += larguraTexto(f, partes[i].txt) + (i + 1 < nPartes ? espacos[i] * tam : 0);
  }
}

// _numero: 512345.0 -> "512.345". Sem printf de ponto flutuante (economiza ~5 KB de
// flash e bastante pilha); só inteiros.
// 0.7.6: com casas decimais (vírgula), arredondado em inteiros: 3123.44 com 1 casa -> "3.123,4"
void precoBR(double v, uint8_t casas, char* out, size_t n) {
  char tmp[28];
  long long esc = 1;
  for (uint8_t i = 0; i < casas; i++) esc *= 10;
  long long r = llround(v * (double)esc);
  bool neg = r < 0;
  if (neg) r = -r;
  snprintf(tmp, sizeof tmp, "%lld", r / esc);
  size_t len = strlen(tmp), o = 0;
  if (neg && o + 1 < n) out[o++] = '-';
  for (size_t i = 0; i < len && o + 1 < n; i++) {
    if (i && (len - i) % 3 == 0 && o + 1 < n) out[o++] = '.';
    out[o++] = tmp[i];
  }
  if (casas && o + 1 + casas < n) {
    out[o++] = ',';
    long long f = r % esc;
    for (int i = casas - 1; i >= 0; i--) { out[o + i] = (char)('0' + f % 10); f /= 10; }
    o += casas;
  }
  out[o] = 0;
}

// arredondar + pct: "+1,23%", nunca "-0,00%"
static double arredondar(double v) {
  double r = round(v * 100.0) / 100.0;
  return r == 0 ? 0.0 : r;
}
static void pctBR(double v, char* out, size_t n) {
  long long c = llround(arredondar(v) * 100.0);   // centésimos
  long long a = c < 0 ? -c : c;
  snprintf(out, n, "%c%lld,%02lld%%", c < 0 ? '-' : '+', a / 100, a % 100);
}

static void montarCabecalho(const EstadoPrincipal* e = nullptr) {
  const Face* f = &F_SB15;
  const char* par = e && e->par ? e->par : "BTC/BRL";
  char ini[2] = {e && e->par ? e->inicial : 'B', 0};
  Tinta t = tintaTexto(f, par);
  float x0 = (W - (22 + 6 + (t.dir - t.esq))) / 2.0f;
  fundo.logo = true;
  fundo.logoCx = x0 + 11;
  fundo.logoCy = 14;
  fundo.logoR = 11.5f;
  fundo.logoSuave = false;
  textoTinta(&F_XB14, ini, x0 + 11, 3, 25, BG, CENTRO);
  textoTinta(f, par, x0 + 28, 3, 25, TEXT, ESQUERDA);
}

static Cor mistura(Cor base, Cor cor) {   // tint = PANEL*0.6 + cor*0.18 (int)
  Cor t;
  t.r = (uint8_t)(base.r * 0.6 + cor.r * 0.18);
  t.g = (uint8_t)(base.g * 0.6 + cor.g * 0.18);
  t.b = (uint8_t)(base.b * 0.6 + cor.b * 0.18);
  return t;
}

static void montarPainel(const EstadoPrincipal& e) {
  if (!e.temDado || e.atrasado) {
    fundo.painelFundo = mistura(PANEL, AMBER);
    fundo.painelBorda = AMBER;
    char rot[40];
    if (!e.temDado) snprintf(rot, sizeof rot, "AGUARDANDO A BINANCE");
    else snprintf(rot, sizeof rot, "SEM ATUALIZAÇÃO HÁ %u MIN", (unsigned)e.minutosAtraso);
    textoTinta(&F_SB11, rot, W / 2.0f, 35, 45, AMBER, CENTRO);
    if (!e.temDado) return;
  }
  double v = arredondar(e.variacao);
  Cor cor = v >= 0 ? GREEN : RED;
  if (!e.atrasado) {
    fundo.painelFundo = mistura(PANEL, cor);
    fundo.painelBorda = cor;
    textoTinta(&F_SB11, e.rotuloVar ? e.rotuloVar : "VARIAÇÃO 24H", W / 2.0f, 35, 45, cor, CENTRO);
  } else {
    cor = MUTED;   // número antigo em cinza, para não parecer atual
  }
  char txt[16];
  pctBR(v, txt, sizeof txt);
  size_t n = strlen(txt);
  char sinal[2] = {txt[0], 0};
  char num[12];
  memcpy(num, txt + 1, n - 2); num[n - 2] = 0;
  Parte partes[3] = {{sinal, false, MEIO}, {num, true, BASE}, {"%", false, MEIO}};
  static const float esp[2] = {0.03f, 0.03f};
  composto(VARIACAO, VARIACAO_N, partes, 3, esp, 50, 139, 224, cor);
}

static void montarPreco(const EstadoPrincipal& e) {
  static const float esp[1] = {0.0f};
  if (!e.temDado) return;   // antes da 1ª cotação o painel já diz "AGUARDANDO A BINANCE"
  char num[24];
  precoBR(e.preco, e.casas, num, sizeof num);
  const char* pre = e.prefixo ? e.prefixo : "R$";
  Parte partes[2] = {{pre, false, ALTO}, {num, true, BASE}};
  if (pre[0]) composto(PRECO, PRECO_N, partes, 2, esp, 151, 203, 232, e.atrasado ? MUTED : TEXT);
  else composto(PRECO, PRECO_N, partes + 1, 1, esp, 151, 203, 232, e.atrasado ? MUTED : TEXT);
}

static void textoRodape(const EstadoPrincipal& e, char* out, size_t n) {
  if (e.temHora) snprintf(out, n, "%02d/%02d/%04d · %02d:%02d:%02d", e.quando.tm_mday, e.quando.tm_mon + 1,
                          e.quando.tm_year + 1900, e.quando.tm_hour, e.quando.tm_min, e.quando.tm_sec);
  else snprintf(out, n, "--/--/---- · --:--:--");
}

static void montarRodape(const EstadoPrincipal& e) {
  char r[32];
  textoRodape(e, r, sizeof r);
  const Face* f = encaixarFace(RODAPE, RODAPE_N, r, 228, 16);
  textoTinta(f, r, W / 2.0f, 212, 234, MUTED, CENTRO, true);
}

void principalChaves(const EstadoPrincipal& e, ChavesPrincipal& k) {
  if (!e.temDado) snprintf(k.painel, sizeof k.painel, "espera");
  else {
    char p[16]; pctBR(e.variacao, p, sizeof p);
    if (e.atrasado) snprintf(k.painel, sizeof k.painel, "atraso %u %s", (unsigned)e.minutosAtraso, p);
    else snprintf(k.painel, sizeof k.painel, "ok %s %s", p, e.rotuloVar ? e.rotuloVar : "");
  }
  if (!e.temDado) snprintf(k.preco, sizeof k.preco, "-");
  else {
    char n[24]; precoBR(e.preco, e.casas, n, sizeof n);
    snprintf(k.preco, sizeof k.preco, "%c%s", e.atrasado ? 'a' : 'o', n);
  }
  textoRodape(e, k.rodape, sizeof k.rodape);
}

void principalDesenhar(Saida& s, const EstadoPrincipal& e, uint8_t regioes) {
  // A cena inteira é montada (barato) e só as regiões pedidas são desenhadas.
  nCena = 0; nCores = 0;
  nRets = 0;
  fundo.painel = true;
  fundo.linhaRodape = true;
  fundo.logo = false;
  fundo.painelFundo = mistura(PANEL, GREEN);
  fundo.painelBorda = GREEN;
  montarCabecalho(&e);
  montarPainel(e);
  montarPreco(e);
  montarRodape(e);
  if (regioes & REG_CAB)    desenharRegiao(s, 0, 28);
  if (regioes & REG_PAINEL) desenharRegiao(s, 29, 146);
  if (regioes & REG_PRECO)  desenharRegiao(s, 147, 206);
  if (regioes & REG_RODAPE) desenharRegiao(s, 207, 239);
}

// ===========================================================================
// Tela Gráfico (velas). Não existe no btc_tela.py: layout próprio, mesmas cores.
//   y 3–25   logo, preço atual (esquerda) e variação do período (direita)
//   y 29–39  período e tamanho das velas
//   y 42–52  máxima (esquerda) e mínima (direita) do período
//   y 56–221 velas (linhas pontilhadas na máxima e na mínima, tracejada no preço atual)
//   y 226–237 horários (ou datas) de 4 velas
// ===========================================================================
static const int GX0 = 4, GX1 = 236, GY0 = 48, GY1 = 221;   // 0.6.6: sem MÁX/MÍN, o gráfico sobe 8 px

static void dataHora(uint32_t t, int32_t fusoS, int& dia, int& mes, int& hora, int& minuto) {
  int64_t s = (int64_t)t + fusoS;
  int32_t dias = (int32_t)(s / 86400);
  int32_t resto = (int32_t)(s % 86400);
  hora = resto / 3600; minuto = (resto / 60) % 60;
  // dias desde 1970-01-01 -> data civil (H. Hinnant)
  int32_t z = dias + 719468, era = z / 146097, doe = z - era * 146097;
  int32_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  int32_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
  dia = doy - (153 * mp + 2) / 5 + 1;
  mes = mp < 10 ? mp + 3 : mp - 9;
}

static uint32_t fnv(uint32_t h, const void* p, size_t n) {
  const uint8_t* b = (const uint8_t*)p;
  while (n--) { h ^= *b++; h *= 16777619u; }
  return h;
}

static double variacaoPeriodo(const EstadoGrafico& e) {
  if (!e.n || e.velas[0].o <= 0) return 0;
  double ult = e.temDado ? e.preco : e.velas[e.n - 1].c;
  return (ult / e.velas[0].o - 1.0) * 100.0;
}

void graficoChave(const EstadoGrafico& e, char* out, size_t n) {
  uint32_t h = 2166136261u;
  h = fnv(h, &e.n, sizeof e.n);
  for (uint8_t i = 0; i < e.n; i++) h = fnv(h, &e.velas[i], sizeof(Vela));
  char p[16]; pctBR(variacaoPeriodo(e), p, sizeof p);
  char num[24]; precoBR(e.temDado ? e.preco : 0, e.casas, num, sizeof num);
  snprintf(out, n, "%08lx %s %s %d %u %s %s", (unsigned long)h, p, num, (int)e.atrasado,
           (unsigned)e.minutosAtraso, e.rotulo ? e.rotulo : "", e.par ? e.par : "");
}

void graficoDesenhar(Saida& s, const EstadoGrafico& e) {
  nCena = 0; nCores = 0;
  nRets = 0;
  fundo.painel = false;
  fundo.linhaRodape = false;
  fundo.logo = true;
  fundo.logoCx = 4 + 11;
  fundo.logoCy = 14;
  fundo.logoR = 11.5f;
  fundo.logoSuave = false;
  char ini[2] = {e.par ? e.inicial : 'B', 0};
  textoTinta(&F_XB14, ini, 4 + 11, 3, 25, BG, CENTRO);

  double atual = e.temDado ? e.preco : (e.n ? e.velas[e.n - 1].c : 0);
  float xDir = 236;                        // 0.7.6: começo do texto da direita (o preço não pode passar dele)
  if (e.atrasado) {
    char rot[32];
    snprintf(rot, sizeof rot, "ATRASO %u MIN", (unsigned)e.minutosAtraso);
    Tinta t = tintaTexto(&F_SB11, rot);
    xDir = 236 - (t.dir - t.esq);
    textoTinta(&F_SB11, rot, xDir, 3, 25, AMBER, ESQUERDA);
  } else if (e.n) {
    double v = arredondar(variacaoPeriodo(e));
    char p[16]; pctBR(v, p, sizeof p);
    Tinta t = tintaTexto(&F_HX17, p);
    xDir = 236 - (t.dir - t.esq);
    textoTinta(&F_HX17, p, xDir, 3, 25, v >= 0 ? GREEN : RED, ESQUERDA);
  }
  if (atual > 0) {
    char num[24], txt[32];
    precoBR(atual, e.casas, num, sizeof num);
    const char* pre = e.prefixo ? e.prefixo : "R$";
    snprintf(txt, sizeof txt, "%s%s%s", pre, pre[0] ? " " : "", num);
    Tinta t = tintaTexto(&F_HB20, txt);
    if (32 + (t.dir - t.esq) + 6 > xDir) snprintf(txt, sizeof txt, "%s", num);   // 0.7.6: sem o prefixo, se encostar
    textoTinta(&F_HB20, txt, 32, 3, 25, e.atrasado ? MUTED : TEXT, ESQUERDA);
  }
  if (e.rotulo) {                          // 0.6.6: 16 px (era 11)
    // 0.7.6: o par antes do período ("XRP/BRL · 1 DIA · 1 H"); se não couber em 16 px, vai em 11 px
    char r[48];
    if (e.par) snprintf(r, sizeof r, "%s · %s", e.par, e.rotulo); else snprintf(r, sizeof r, "%s", e.rotulo);
    const Face* f = larguraTexto(&F_RT16, r) <= 232 ? &F_RT16 : &F_SB11;
    textoTinta(f, r, W / 2.0f, 29, 41, MUTED, CENTRO);
  }

  if (!e.n) {
    textoTinta(&F_SB11, "AGUARDANDO O HISTÓRICO", W / 2.0f, 130, 140, AMBER, CENTRO);
    desenharRegiao(s, 0, 239);
    return;
  }
  float hi = e.velas[0].h, lo = e.velas[0].l;
  for (uint8_t i = 1; i < e.n; i++) {
    if (e.velas[i].h > hi) hi = e.velas[i].h;
    if (e.velas[i].l < lo) lo = e.velas[i].l;
  }
  if (e.temDado && atual > hi) hi = (float)atual;
  if (e.temDado && atual < lo) lo = (float)atual;
  float minimo = 1;                        // 0.7.6: 1 unidade da última casa do preço (BTC/BRL: R$ 1, como antes)
  for (uint8_t i = 0; i < e.casas; i++) minimo /= 10;
  if (hi - lo < minimo) { hi += minimo; lo -= minimo; }
  const float escala = (GY1 - GY0) / (hi - lo);
  auto yDe = [&](float v) { return GY0 + (int)((hi - v) * escala + 0.5f); };

  // 0.6.6 (Leon): sem os textos MÁX/MÍN (as linhas de cima e de baixo continuam marcando a faixa)
  char txt[28];
  const Cor GRADE = {48, 54, 70};
  retangulo(GX0, GY0, GX1 - GX0, 1, GRADE, 2);               // máxima
  retangulo(GX0, GY1, GX1 - GX0, 1, GRADE, 2);               // mínima

  uint8_t nMax = e.nMax ? e.nMax : e.n;
  int slot = (GX1 - GX0) / nMax;
  int x0 = GX0 + ((GX1 - GX0) - slot * nMax) / 2;
  int corpo = slot - 2 > 1 ? slot - 2 : 1;
  for (uint8_t i = 0; i < e.n; i++) {
    const Vela& v = e.velas[i];
    int sx = x0 + (nMax - e.n + i) * slot;
    Cor c = v.c >= v.o ? GREEN : RED;
    int yh = yDe(v.h), yl = yDe(v.l);
    int yo = yDe(v.o), yc = yDe(v.c);
    int ytop = yo < yc ? yo : yc, ybot = yo < yc ? yc : yo;
    retangulo(sx + slot / 2, yh, 1, yl - yh + 1, c);          // pavio
    retangulo(sx + (slot - corpo) / 2, ytop, corpo, ybot - ytop + 1, c);   // corpo (mín. 1 px)
  }
  if (atual > 0) retangulo(GX0, yDe((float)atual), GX1 - GX0, 1, e.atrasado ? MUTED : TEXT, 3);

  // Rótulos de tempo. Até 1 dia (0.6.1): horas redondas (HH:MM), no início das velas que caem num
  // múltiplo de um passo "bonito" do horário local, escolhido para dar 3 ou 4 rótulos (1 h: a cada
  // 15 min; 4 h: 1 h; 6 h: 2 h; 12 h: 3 h; 1 dia: 6 h). Acima de 1 dia: datas, nas velas em 1/8, 3/8,
  // 5/8 e 7/8 (as velas de 6 h da Binance seguem o UTC e não caem na meia-noite de Brasília).
  // Posições de cada vaga pela última vela: vagas vazias à esquerda (histórico incompleto) também têm hora.
  static const uint32_t PASSOS[] = {300, 600, 900, 1800, 3600, 7200, 10800, 14400, 21600, 43200};
  const uint32_t span = (uint32_t)nMax * e.intervaloS;
  int idxs[8], nIdx = 0;
  bool horas = e.intervaloS < 86400 && span <= 86400;
  if (horas && e.n) {
    uint32_t passo = 0;
    for (uint32_t p : PASSOS) if (p % e.intervaloS == 0 && span / p <= 4) { passo = p; break; }
    int64_t tUlt = (int64_t)e.velas[e.n - 1].t;
    for (int idx = 0; passo && idx < nMax && nIdx < 8; idx++) {
      int64_t t = tUlt - (int64_t)(nMax - 1 - idx) * e.intervaloS;
      int64_t loc = t + e.fusoS;
      if (((loc % passo) + passo) % passo == 0) idxs[nIdx++] = idx;
    }
    if (!passo || nIdx < 2) nIdx = 0;        // sem passo que caiba: posições fixas (ainda em HH:MM)
  } else if (e.n) {
    // 0.6.2: mais de 1 dia: a data na primeira vela de cada dia (horário local), a cada 1 ou 2 dias, para
    // dar no máximo 4 (3 dias: todo dia; 1 semana: dia sim, dia não). Nas posições fixas a mesma data
    // se repetia (3 dias com velas de 4 h: "21/11 21/11 22/11").
    uint32_t dias = span / 86400, passoD = dias <= 4 ? 1 : 2;
    int64_t tUlt = (int64_t)e.velas[e.n - 1].t;
    int64_t diaAnt = INT64_MIN;
    for (int idx = 0; idx < nMax && nIdx < 8; idx++) {
      int64_t loc = tUlt - (int64_t)(nMax - 1 - idx) * e.intervaloS + e.fusoS;
      int64_t dia = loc >= 0 ? loc / 86400 : (loc - 86399) / 86400;
      if (idx > 0 && dia != diaAnt && dia % passoD == 0) idxs[nIdx++] = idx;
      diaAnt = dia;
    }
    if (nIdx < 2) nIdx = 0;
  }
  if (!nIdx) for (int k = 0; k < 4; k++) idxs[nIdx++] = (nMax * (2 * k + 1)) / 8;
  for (int k = 0; k < nIdx; k++) {
    int idxSlot = idxs[k];
    int i = idxSlot - (nMax - e.n);
    if (i < 0 || i >= e.n) continue;
    int d, m, h, mi;
    dataHora(e.velas[i].t, e.fusoS, d, m, h, mi);
    if (horas) snprintf(txt, sizeof txt, "%02d:%02d", h, mi);
    else snprintf(txt, sizeof txt, "%02d/%02d", d, m);
    float cx = x0 + idxSlot * slot + slot / 2.0f;
    Tinta tt = tintaTexto(&F_SB11, txt);
    float meia = (tt.dir - tt.esq) / 2;
    if (cx - meia < 2) cx = 2 + meia;
    if (cx + meia > 238) cx = 238 - meia;
    textoTinta(&F_SB11, txt, cx, 226, 237, MUTED, CENTRO);
  }
  desenharRegiao(s, 0, 239);
}

// ---------------------------------------------------------------------------
// Telas de sistema: partida (conectando) e sem Wi-Fi (instruções da rede de configuração)
// Desenhadas em faixas: a cena de cada faixa é montada e desenhada antes da próxima, então
// o texto longo não esbarra no limite de glifos (MAX_COLOCADOS).
// ---------------------------------------------------------------------------
static void limparCena() {
  nCena = 0; nRets = 0; nCores = 0;
  fundo.painel = false; fundo.linhaRodape = false; fundo.logo = false;
}

// Texto pela linha de base (não pela tinta: a linha não sobe/desce com "g", "p", "Á"...),
// centralizado ou à direita pelo avanço; cortado com "..." se passar de larguraMax.
static void textoLinha(const Face* f, const char* s, float x, float baseY, Cor cor, int alinha, float larguraMax) {
  char b[80];
  strncpy(b, s, sizeof b - 1); b[sizeof b - 1] = 0;
  if (larguraTexto(f, b) > larguraMax) {
    size_t n = strlen(b);
    while (n > 0) {
      do { n--; } while (n > 0 && ((uint8_t)b[n] & 0xC0) == 0x80);   // não corta no meio de um UTF-8
      memcpy(b + n, "...", 4);
      if (larguraTexto(f, b) <= larguraMax) break;
    }
  }
  float w = larguraTexto(f, b);
  float x0 = alinha == 0 ? x - w / 2 : alinha > 0 ? x - w : x;
  colocarTexto(f, b, x0, baseY, cor);
}

// 0.4.6: a senha precisa caber inteira nas telas de emergência ("senha: ..." na tela sem Wi-Fi)
bool senhaCabeNaTela(const char* senha) {
  char b[48];
  snprintf(b, sizeof b, "Senha: %s", senha);   // 0.6.9: "Senha:" (maiúscula, na tela de acesso)
  return larguraTexto(&F_TX15, b) <= 228;
}

// Tela de acesso (0.6.9; 0.7.1: senha em fonte grande): cabeçalho, "Acesse <IP>", "Usuário: admin",
// "Senha:" e, embaixo, a senha na PS28 (28 px), em uma linha se couber ou em duas, quebrando depois de
// um hífen. Senha escolhida com caracteres fora da PS28: na TX15, como antes.
static bool temTodos(const Face* f, const char* s) {
  GlifoDef g;
  for (; *s; s++) if (!acharGlifo(f, (uint8_t)*s, g)) return false;
  return true;
}

void acessoDesenhar(Saida& s, const char* acesse, const char* usuario, const char* senha, const char* versao) {
  limparCena();
  montarCabecalho();
  desenharRegiao(s, 0, 30);
  struct L { const char* t; int y0, y1, base; };
  const L linhas[] = {{acesse, 31, 64, 56}, {usuario, 65, 92, 84}, {"Senha:", 93, 122, 116}};
  for (const L& l : linhas) {
    limparCena();
    textoLinha(&F_TX15, l.t, 120, l.base, TEXT, 0, 232);
    desenharRegiao(s, l.y0, l.y1);
  }
  limparCena();                              // senha: 123..213
  const Face* f = temTodos(&F_PS28, senha) ? &F_PS28 : &F_TX15;
  if (larguraTexto(f, senha) <= 232) {
    textoLinha(f, senha, 120, f == &F_PS28 ? 170 : 160, ORANGE, 0, 232);
  } else {                                   // duas linhas: quebra no último hífen que deixa a 1ª caber
    char a[40], b[40];
    size_t n = strlen(senha), corte = n / 2;
    for (size_t i = 1; i < n; i++) {
      if (senha[i - 1] != '-') continue;
      memcpy(a, senha, i); a[i] = 0;
      if (larguraTexto(f, a) <= 232) corte = i;
    }
    if (corte >= sizeof a) corte = sizeof a - 1;
    memcpy(a, senha, corte); a[corte] = 0;
    strncpy(b, senha + corte, sizeof b - 1); b[sizeof b - 1] = 0;
    int b1 = f == &F_PS28 ? 155 : 150, b2 = f == &F_PS28 ? 194 : 172;
    textoLinha(f, a, 120, b1, ORANGE, 0, 236);
    textoLinha(f, b, 120, b2, ORANGE, 0, 236);
  }
  desenharRegiao(s, 123, 213);
  limparCena();                              // versão
  textoLinha(&F_SB11, versao, 234, 233, MUTED, 1, 60);
  desenharRegiao(s, 214, 239);
}


// Logo "B" grande e até 3 linhas (a 1ª em branco, as outras em laranja); versão no canto.
void logoDesenhar(Saida& s, const char* l1, const char* l2, const char* l3, const char* versao) {
  const char* l[3] = {l1, l2, l3};
  int n = l3 ? 3 : l2 ? 2 : 1;
  int cy = n == 1 ? 96 : 82;                 // com mais linhas o logo sobe
  int base0 = n == 1 ? 194 : n == 2 ? 178 : 166;
  limparCena();
  fundo.logo = true; fundo.logoCx = 120; fundo.logoCy = cy; fundo.logoR = 56; fundo.logoSuave = true;
  Tinta t = tintaTexto(&F_XB96, "B");
  colocarTexto(&F_XB96, "B", 120 - (t.esq + t.dir) / 2.0f, cy - (t.topo + t.base) / 2.0f, BG);
  int y = base0 - 17;                        // a faixa de cada linha vai de base-17 a base+4
  desenharRegiao(s, 0, y - 1);
  for (int i = 0; i < n; i++) {
    limparCena();
    if (l[i]) textoLinha(&F_TX15, l[i], 120, base0 + i * 22, i ? ORANGE : TEXT, 0, 228);
    int fim = i == n - 1 ? 215 : base0 + i * 22 + 4;
    desenharRegiao(s, y, fim);
    y = fim + 1;
  }
  limparCena();
  textoLinha(&F_SB11, versao, 234, 233, MUTED, 1, 120);
  desenharRegiao(s, 216, 239);
}

void faixaDesenhar(Saida& s, int y0, int y1, const char* texto) {
  limparCena();
  if (texto) textoLinha(&F_TX15, texto, 120, (y0 + y1) / 2 + 6, TEXT, 0, 232);
  desenharRegiao(s, y0, y1);
}

void partidaDesenhar(Saida& s, const char* linha, const char* versao) {
  logoDesenhar(s, linha, nullptr, nullptr, versao);
}

void semWifiDesenhar(Saida& s, const EstadoSemWifi& e, bool tudo) {
  // cabeçalho do relógio; uma linha de texto a cada 20 px (a 3ª é a contagem); versão no canto
  char prox[40];
  if (e.proximaS) snprintf(prox, sizeof prox, "nova tentativa em %u s", e.proximaS);
  else snprintf(prox, sizeof prox, "tentando conectar...");
  const int yProx = 31 + 2 * 20;
  if (!tudo) {                               // só a contagem mudou: só a faixa dela
    limparCena();
    textoLinha(&F_TX15, prox, 120, yProx + 15, MUTED, 0, 232);
    desenharRegiao(s, yProx, yProx + 19);
    return;
  }
  limparCena();
  montarCabecalho();
  desenharRegiao(s, 0, 30);
  struct L { const char* t; Cor c; };
  char rede[48], ap[48], senha[48], ip[40];
  snprintf(rede, sizeof rede, "%s", e.rede && e.rede[0] ? e.rede : "nenhuma rede configurada");
  snprintf(ap, sizeof ap, "rede: %s", e.apNome);
  snprintf(senha, sizeof senha, "senha: %s", e.apSenha);
  snprintf(ip, sizeof ip, "http://%s", e.apIp);
  const L linhas[] = {
    {"Sem Wi-Fi", AMBER}, {rede, MUTED}, {prox, MUTED}, {"", BG},
    {"Para configurar, conecte-se à", TEXT}, {ap, ORANGE}, {senha, ORANGE},
    {"e abra no navegador", TEXT}, {ip, ORANGE},
  };
  int y = 31;
  for (const L& l : linhas) {
    limparCena();
    if (l.t[0]) textoLinha(&F_TX15, l.t, 120, y + 15, l.c, 0, 232);
    desenharRegiao(s, y, y + 19);
    y += 20;
  }
  limparCena();                              // y = 211: versão
  textoLinha(&F_SB11, e.versao, 234, 233, MUTED, 1, 60);
  desenharRegiao(s, y, 239);
}
