// Configuração salva (ver config.h)
#include "config.h"
#include <string.h>
#include <stdlib.h>

uint32_t cfgCrc(const void* p, size_t n) {
  const uint8_t* b = (const uint8_t*)p;
  uint32_t c = 0xFFFFFFFFUL;
  while (n--) {
    c ^= *b++;
    for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320UL & (0UL - (c & 1)));
  }
  return ~c;
}

static uint32_t endSlot(int i) { return CFG_SETOR + CFG_INICIO + (uint32_t)i * CFG_TAM_SLOT; }

static bool valido(const Config& c) {
  return c.magia == CFG_MAGIA && c.versao == CFG_VERSAO && c.tamanho == sizeof(Config) &&
         c.crc == cfgCrc(&c, offsetof(Config, crc));
}

static bool livre(const Config& c) {
  const uint32_t* w = (const uint32_t*)&c;
  for (size_t i = 0; i < sizeof(Config) / 4; i++) if (w[i] != 0xFFFFFFFFUL) return false;
  return true;
}

// Um slot de 256 B em leitura: no heap só enquanto é usado (nem na pilha, que tem pouca folga,
// nem fixo na RAM, já que ler e salvar são raros)
struct Temp {
  Config* c = (Config*)malloc(sizeof(Config));
  ~Temp() { free(c); }
};

bool cfgCarregar(const FlashOps& f, Config& c, int8_t& slot) {
  bool achou = false;
  slot = -1;
  Temp t; if (!t.c) return false;
  Config& tmp = *t.c;
  for (int i = 0; i < CFG_SLOTS; i++) {
    if (!f.ler(endSlot(i), (uint32_t*)&tmp, sizeof tmp)) continue;
    if (valido(tmp) && (!achou || tmp.seq > c.seq)) { c = tmp; achou = true; slot = (int8_t)i; }
  }
  return achou;
}

// Compara a flash com buf em blocos de 64 B na pilha (0.6.9: sem um 2º buffer de 512 B no heap)
static bool confere(const FlashOps& f, uint32_t end, const uint32_t* buf, size_t n) {
  uint32_t blk[16];
  for (size_t i = 0; i < n; i += sizeof blk) {
    size_t m = n - i < sizeof blk ? n - i : sizeof blk;
    if (!f.ler(end + i, blk, m) || memcmp(blk, (const uint8_t*)buf + i, m)) return false;
  }
  return true;
}

// Apaga o setor e regrava os 512 B do original exatamente como estavam.
// 0.6.9: toda a memória necessária é pedida ANTES de apagar (antes, o buffer da conferência era
// alocado depois; se faltasse memória ali, o setor ficava apagado sem o original conferido).
CfgResultado cfgApagarPreservando(const FlashOps& f) {
  uint32_t* orig = (uint32_t*)malloc(CFG_ORIGINAL);
  if (!orig) return CFG_SEM_MEMORIA;
  CfgResultado r = CFG_ERRO_ORIGINAL;
  if (!f.ler(CFG_SETOR, orig, CFG_ORIGINAL)) { r = CFG_ERRO_LER; goto fim; }
  if (!f.apagar(CFG_SETOR / 4096)) { r = CFG_ERRO_APAGAR; goto fim; }
  // depois de apagado, regrava (gravar de novo os mesmos dados é inofensivo na NOR)
  for (int tent = 0; tent < 3; tent++) {
    if (f.gravar(CFG_SETOR, orig, CFG_ORIGINAL) && confere(f, CFG_SETOR, orig, CFG_ORIGINAL)) { r = CFG_OK; break; }
  }
fim:
  free(orig);
  return r;
}
static CfgResultado apagarPreservando(const FlashOps& f) { return cfgApagarPreservando(f); }

CfgResultado cfgSalvar(const FlashOps& f, Config& c, uint32_t seqAtual, int8_t& slot, bool& apagou,
                       bool forcarApagar) {
  apagou = false;
  c.magia = CFG_MAGIA;
  c.seq = seqAtual + 1;
  c.versao = CFG_VERSAO;
  c.tamanho = sizeof(Config);
  memset(c.reserva, 0, sizeof c.reserva);
  c.crc = cfgCrc(&c, offsetof(Config, crc));
  Temp t; if (!t.c) return CFG_SEM_MEMORIA;
  Config& tmp = *t.c;
  int livreEm = -1;
  for (int i = 0; i < CFG_SLOTS && livreEm < 0 && !forcarApagar; i++) {
    if (!f.ler(endSlot(i), (uint32_t*)&tmp, sizeof tmp)) return CFG_ERRO_LER;
    if (livre(tmp)) livreEm = i;
  }
  if (livreEm < 0) {                       // todas usadas: apaga (preservando o original) e recomeça
    CfgResultado r = apagarPreservando(f);
    if (r != CFG_OK) return r;
    apagou = true;
    livreEm = 0;
  }
  if (!f.gravar(endSlot(livreEm), (const uint32_t*)&c, sizeof c)) return CFG_ERRO_GRAVAR;
  if (!f.ler(endSlot(livreEm), (uint32_t*)&tmp, sizeof tmp) || memcmp(&tmp, &c, sizeof c)) return CFG_ERRO_CONFERIR;
  slot = (int8_t)livreEm;
  return CFG_OK;
}

CfgResultado cfgApagarTudo(const FlashOps& f) {
  Temp t; if (!t.c) return CFG_SEM_MEMORIA;
  Config& tmp = *t.c;
  for (int i = 0; i < CFG_SLOTS; i++) {   // já está tudo apagado? então não mexe na flash
    if (!f.ler(endSlot(i), (uint32_t*)&tmp, sizeof tmp)) return CFG_ERRO_LER;
    if (!livre(tmp)) return apagarPreservando(f);
  }
  return CFG_OK;
}

bool cfgPartidaLer(const FlashOps& f, int16_t& livre, uint8_t& anterior) {
  uint32_t blk[16];
  livre = -1; anterior = PART_LIVRE;
  for (int i = 0; i < CFG_PARTIDAS_N; i += (int)sizeof blk) {
    if (!f.ler(CFG_SETOR + CFG_PARTIDAS_INI + (uint32_t)i, blk, sizeof blk)) return false;
    const uint8_t* b = (const uint8_t*)blk;
    for (int k = 0; k < (int)sizeof blk; k++) {
      if (b[k] == PART_LIVRE) { livre = (int16_t)(i + k); return true; }
      anterior = b[k];
    }
  }
  return true;                             // cheia: livre = -1, anterior = a última
}

bool cfgPartidaMarcar(const FlashOps& f, int16_t idx, uint8_t estado) {
  if (idx < 0 || idx >= CFG_PARTIDAS_N) return false;
  uint32_t end = CFG_SETOR + CFG_PARTIDAS_INI + ((uint32_t)idx & ~3u);
  uint32_t w = 0xFFFFFFFFUL;               // os outros 3 bytes em 0xFF: gravar 1 não muda nada na NOR
  ((uint8_t*)&w)[idx & 3] = estado;
  if (!f.gravar(end, &w, 4)) return false;
  uint32_t l;
  return f.ler(end, &l, 4) && ((uint8_t*)&l)[idx & 3] == estado;
}

const char* cfgTexto(CfgResultado r) {
  switch (r) {
    case CFG_OK: return "ok";
    case CFG_SEM_MEMORIA: return "sem memória";
    case CFG_ERRO_LER: return "erro ao ler a flash";
    case CFG_ERRO_APAGAR: return "erro ao apagar o setor";
    case CFG_ERRO_GRAVAR: return "erro ao gravar";
    case CFG_ERRO_CONFERIR: return "gravado diferente do esperado";
    case CFG_ERRO_ORIGINAL: return "erro ao regravar os dados do original";
  }
  return "?";
}
