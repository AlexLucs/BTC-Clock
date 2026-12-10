// Teste da configuração salva com um setor de flash simulado (NOR: gravar só zera bits; apagar = 0xFF).
// g++ -O2 -I.. teste_config.cpp -o teste_config      (0.6.9: inclui o config.cpp, para simular falta de memória)
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stddef.h>
static int mallocs = 0, falharMalloc = -1;  // falharMalloc = n: o n-ésimo malloc (a partir de 0) devolve nullptr
static void* testeMalloc(size_t n) { return mallocs++ == falharMalloc ? nullptr : malloc(n); }
#define malloc testeMalloc
#include "../config.cpp"
#undef malloc

static uint8_t setor[4096];
static int apagamentos = 0, gravacoes = 0;
static bool falharGravacao = false;
static int falharLeituraApos = -1;           // a partir da n-ésima leitura (contando de 0), ler falha
static int leituras = 0;
static int cortarApos = -1;                 // simula queda de energia: grava só os primeiros N bytes

static bool ler(uint32_t e, uint32_t* b, size_t n) {
  if (e < CFG_SETOR || e + n > CFG_SETOR + 4096 || n % 4 || e % 4) return false;
  if (falharLeituraApos >= 0 && leituras++ >= falharLeituraApos) return false;
  memcpy(b, setor + (e - CFG_SETOR), n);
  return true;
}
static bool gravar(uint32_t e, const uint32_t* b, size_t n) {
  if (e < CFG_SETOR || e + n > CFG_SETOR + 4096 || n % 4 || e % 4 || falharGravacao) return false;
  const uint8_t* s = (const uint8_t*)b;
  size_t lim = cortarApos >= 0 ? (size_t)cortarApos : n;
  for (size_t i = 0; i < n && i < lim; i++) setor[e - CFG_SETOR + i] &= s[i];   // NOR
  gravacoes++;
  return cortarApos < 0;
}
static bool apagar(uint32_t s) {
  if (s != CFG_SETOR / 4096) return false;
  memset(setor, 0xFF, sizeof setor);
  apagamentos++;
  return true;
}
static const FlashOps F = {ler, gravar, apagar};

static int falhas = 0;
#define CONFERE(c, m) do { if (!(c)) { printf("FALHOU: %s\n", m); falhas++; } } while (0)

int main() {
  // setor como o original deixa: 512 B de dados e o resto 0xFF
  memset(setor, 0xFF, sizeof setor);
  uint8_t original[CFG_ORIGINAL];
  srand(3);
  for (auto& b : original) b = (uint8_t)rand();
  memcpy(setor, original, sizeof original);

  Config c; int8_t slot;
  CONFERE(!cfgCarregar(F, c, slot) && slot == -1, "sem configuração no início");

  uint32_t seq = 0;
  for (int i = 1; i <= 30; i++) {
    Config n; memset(&n, 0, sizeof n);
    n.d.brilho = (uint8_t)i; n.d.durGraficoS = (uint16_t)(i * 7);
    snprintf(n.d.senha, sizeof n.d.senha, "senha%02d", i);
    bool apagou;
    CfgResultado r = cfgSalvar(F, n, seq, slot, apagou);
    CONFERE(r == CFG_OK, "salvar");
    CONFERE(apagou == (i == 13 || i == 25), "apaga só quando as 12 posições estão usadas");
    Config l;
    CONFERE(cfgCarregar(F, l, slot) && l.d.brilho == i && l.d.durGraficoS == i * 7 && !strcmp(l.d.senha, n.d.senha),
            "lê a mais recente");
    seq = l.seq;
    CONFERE(!memcmp(setor, original, sizeof original), "512 B do original intactos");
  }
  CONFERE(apagamentos == 2, "2 apagamentos em 30 gravações");
  CONFERE(seq == 30, "sequência");

  // queda de energia no meio de uma gravação: a posição fica inválida e vale a anterior
  { Config n; memset(&n, 0, sizeof n); n.d.brilho = 99; bool apagou;
    cortarApos = 100; cfgSalvar(F, n, seq, slot, apagou); cortarApos = -1;
    Config l; CONFERE(cfgCarregar(F, l, slot) && l.d.brilho == 30, "gravação cortada é ignorada");
    n.d.brilho = 98;
    CONFERE(cfgSalvar(F, n, l.seq, slot, apagou) == CFG_OK, "salva depois da queda");
    CONFERE(cfgCarregar(F, l, slot) && l.d.brilho == 98, "a nova vale");
    seq = l.seq; }

  // um byte trocado num slot invalida só ele (CRC)
  { Config l; cfgCarregar(F, l, slot);
    setor[CFG_INICIO + slot * CFG_TAM_SLOT + 40] ^= 0x01;
    Config m; CONFERE(cfgCarregar(F, m, slot) && m.d.brilho != 98, "CRC rejeita posição corrompida"); }

  // o original salvou algo (apaga o setor e grava só 512 B): volta aos padrões
  { memset(setor, 0xFF, sizeof setor); memcpy(setor, original, sizeof original);
    Config l; CONFERE(!cfgCarregar(F, l, slot), "original apagou o setor: padrões"); }

  // restaurar padrão: apaga preservando o original; sem nada salvo, não mexe na flash
  { Config n; memset(&n, 0, sizeof n); bool apagou; cfgSalvar(F, n, 0, slot, apagou);
    int a0 = apagamentos;
    CONFERE(cfgApagarTudo(F) == CFG_OK && apagamentos == a0 + 1, "restaurar padrão apaga");
    Config l; CONFERE(!cfgCarregar(F, l, slot), "sem configuração depois de restaurar");
    CONFERE(!memcmp(setor, original, sizeof original), "original intacto depois de restaurar");
    CONFERE(cfgApagarTudo(F) == CFG_OK && apagamentos == a0 + 1, "restaurar de novo não apaga");
    bool resto = true; for (int i = CFG_ORIGINAL; i < 4096; i++) if (setor[i] != 0xFF) resto = false;
    CONFERE(resto, "resto do setor 0xFF"); }

  // falha de gravação é informada
  { Config n; memset(&n, 0, sizeof n); bool apagou;
    falharGravacao = true; CONFERE(cfgSalvar(F, n, 0, slot, apagou) == CFG_ERRO_GRAVAR, "erro de gravação"); falharGravacao = false; }

  // ---------- 0.6.9 ----------
  // falta de memória: nada é apagado (a única alocação vem antes do apagamento)
  { memset(setor, 0xFF, sizeof setor); memcpy(setor, original, sizeof original);
    uint32_t sq = 0;
    for (int i = 0; i < CFG_SLOTS; i++) { Config n; memset(&n, 0, sizeof n); n.d.brilho = (uint8_t)(i + 1); bool ap;
      CONFERE(cfgSalvar(F, n, sq, slot, ap) == CFG_OK, "enche as 12 posições"); sq = n.seq; }
    for (int k = 0; k < 3; k++) {             // cada malloc do caminho de gravação (slot de trabalho, original, ...)
      int a0 = apagamentos; Config n; memset(&n, 0, sizeof n); n.d.brilho = 77; bool ap;
      mallocs = 0; falharMalloc = k;
      CfgResultado r = cfgSalvar(F, n, sq, slot, ap);
      falharMalloc = -1;
      if (r == CFG_SEM_MEMORIA) {
        CONFERE(apagamentos == a0, "sem memória: o setor não foi apagado");
        Config l; CONFERE(cfgCarregar(F, l, slot) && l.d.brilho == CFG_SLOTS, "sem memória: a configuração anterior continua");
      } else {
        CONFERE(r == CFG_OK, "sem falha de malloc nessa etapa: salva");
        Config l; CONFERE(cfgCarregar(F, l, slot) && l.d.brilho == 77, "salvou");
        break;
      }
    }
    CONFERE(!memcmp(setor, original, sizeof original), "original intacto (falta de memória)"); }

  // leitura falhando depois de apagar: tenta de novo e informa o erro, sem cair na falta de memória
  { memset(setor, 0xFF, sizeof setor); memcpy(setor, original, sizeof original);
    leituras = 0; falharLeituraApos = 1;       // lê o original (0) e falha na conferência
    CfgResultado r = cfgApagarPreservando(F);
    falharLeituraApos = -1;
    CONFERE(r == CFG_ERRO_ORIGINAL, "conferência falhando: erro do original");
    CONFERE(!memcmp(setor, original, sizeof original), "o original foi regravado mesmo assim");
    CONFERE(cfgApagarPreservando(F) == CFG_OK, "apagar preservando funciona"); }

  // registro de partidas
  { memset(setor, 0xFF, sizeof setor); memcpy(setor, original, sizeof original);
    int16_t livre; uint8_t ant;
    CONFERE(cfgPartidaLer(F, livre, ant) && livre == 0 && ant == PART_LIVRE, "partidas: vazio");
    // partida longa (passa de 10 s), depois uma curta, depois a seguinte vê a curta
    CONFERE(cfgPartidaMarcar(F, 0, PART_INICIO) && cfgPartidaMarcar(F, 0, PART_10S), "partida 0 passou de 10 s");
    CONFERE(cfgPartidaLer(F, livre, ant) && livre == 1 && ant == PART_10S, "anterior = passou de 10 s");
    CONFERE(cfgPartidaMarcar(F, 1, PART_INICIO), "partida 1 começou");
    CONFERE(cfgPartidaLer(F, livre, ant) && livre == 2 && ant == PART_INICIO, "anterior = desligada antes de 10 s");
    // as partidas não tocam no original nem nas posições
    Config n; memset(&n, 0, sizeof n); n.d.brilho = 5; bool ap;
    CONFERE(cfgSalvar(F, n, 0, slot, ap) == CFG_OK && slot == 0, "salva com partidas registradas");
    CONFERE(!memcmp(setor, original, sizeof original), "partidas: original intacto");
    // encher a região: cheia devolve -1 e a última
    for (int i = 2; i < CFG_PARTIDAS_N; i++) cfgPartidaMarcar(F, (int16_t)i, i % 2 ? PART_INICIO : PART_10S);
    CONFERE(cfgPartidaLer(F, livre, ant) && livre == -1 && ant == PART_INICIO, "partidas: cheia");
    // limpar (salvar forçando o apagamento): configuração e original preservados, partidas zeradas
    int a0 = apagamentos; Config l; cfgCarregar(F, l, slot);
    CONFERE(cfgSalvar(F, l, l.seq, slot, ap, true) == CFG_OK && ap && apagamentos == a0 + 1 && slot == 0, "forçar apagamento");
    Config m; CONFERE(cfgCarregar(F, m, slot) && m.d.brilho == 5, "configuração mantida ao limpar as partidas");
    CONFERE(cfgPartidaLer(F, livre, ant) && livre == 0 && ant == PART_LIVRE, "partidas zeradas");
    CONFERE(!memcmp(setor, original, sizeof original), "original intacto ao limpar as partidas");
    // energia cortada no meio da marca de 10 s: o byte só perde bits (nunca vira livre)
    cfgPartidaMarcar(F, 0, PART_INICIO);
    cortarApos = 0; cfgPartidaMarcar(F, 0, PART_10S); cortarApos = -1;
    CONFERE(cfgPartidaLer(F, livre, ant) && livre == 1 && ant == PART_INICIO, "marca cortada: conta como curta");
    // posição fora da faixa
    CONFERE(!cfgPartidaMarcar(F, -1, PART_INICIO) && !cfgPartidaMarcar(F, CFG_PARTIDAS_N, PART_INICIO), "fora da faixa"); }

  // 0.8.3: última verificação e versão encontrada na antiga reserva: registro antigo (reserva zerada) lê
  // "nunca"; regravar o último registro trocando só esses campos mantém o resto e a CRC confere
  { memset(setor, 0xFF, sizeof setor); Config c; int8_t slot; bool apagou;
    CONFERE(offsetof(ConfigDados, atuVerifT) >= 228, "campos novos depois dos da 0.7.7 (na antiga reserva)");
    memset(&c, 0, sizeof c); strcpy(c.d.senha, "abcd-efgh-jkmn"); strcpy(c.d.ssid, "MinhaRede"); c.d.brilho = 37;
    CONFERE(cfgSalvar(F, c, 0, slot, apagou) == CFG_OK, "salvar registro sem os campos");
    Config l; CONFERE(cfgCarregar(F, l, slot) && l.d.atuVerifT == 0 && !(l.d.atuVer[0] | l.d.atuVer[1] | l.d.atuVer[2]), "antigo: nunca verificou");
    uint32_t seq = l.seq;
    l.d.atuVerifT = 1765400000UL; l.d.atuVer[0] = 0; l.d.atuVer[1] = 8; l.d.atuVer[2] = 4;
    CONFERE(cfgSalvar(F, l, seq, slot, apagou) == CFG_OK && l.seq == seq + 1, "regravar com a verificação");
    Config k; CONFERE(cfgCarregar(F, k, slot) && k.d.atuVerifT == 1765400000UL && k.d.atuVer[1] == 8 && k.d.atuVer[2] == 4, "verificação lida de volta");
    CONFERE(!strcmp(k.d.senha, "abcd-efgh-jkmn") && !strcmp(k.d.ssid, "MinhaRede") && k.d.brilho == 37, "resto do registro mantido");
    for (int i = 0; i < 30; i++) { k.d.atuVerifT += 604800; uint32_t s0 = k.seq; CONFERE(cfgSalvar(F, k, s0, slot, apagou) == CFG_OK, "30 semanas"); }
    Config u; CONFERE(cfgCarregar(F, u, slot) && u.d.atuVerifT == 1765400000UL + 30UL * 604800 && !strcmp(u.d.senha, "abcd-efgh-jkmn"), "depois de apagar o setor"); }

  printf(falhas ? "%d falha(s)\n" : "todos os testes passaram\n", falhas);
  printf("sizeof(ConfigDados) = %zu, apagamentos = %d, gravações = %d\n", sizeof(ConfigDados), apagamentos, gravacoes);
  return falhas != 0;
}
