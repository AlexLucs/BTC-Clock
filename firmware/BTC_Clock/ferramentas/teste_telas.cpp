// 0.7.7: telas da configuração (Principal com até 3 pares, gráficos livres) e a conversão da configuração
// da 0.7.6; tabela de pares das rotas /api/principal e /api/graficos (símbolos que ficam não mudam de
// posição; limite de 3 diferentes).
// Uso: py extrair_telas.py ; g++ -std=c++17 -I.. teste_telas.cpp -o teste_telas ; ./teste_telas
#include <cstdint>
#include <cstdio>
#include <cstring>
#define PROGMEM
#define PSTR(x) x
#define strcpy_P strcpy
#include "../pares.h"
#include "../graficos.h"
#include "../config.h"
static char parSim[MAX_PARES][TAM_SIMBOLO] = {"BTCBRL"};
#include "_telas.h"

static int falhas = 0;
#define CONFERE(c) do { if (!(c)) { printf("FALHOU linha %d: %s\n", __LINE__, #c); falhas++; } } while (0)

int main() {
  char sims[MAX_PARES][TAM_SIMBOLO]; uint8_t nP, pS[3], nG, gPer[3], gPar[3];
  // 1) configuração zerada (versões antigas, sem pares): BTCBRL, 1 gráfico do "periodo"
  { ConfigDados d; memset(&d, 0, sizeof d); d.periodo = 2;
    telasDaConfig(d, sims, nP, pS, nG, gPer, gPar);
    CONFERE(!strcmp(sims[0], "BTCBRL") && nP == 1 && pS[0] == 0 && nG == 1 && gPer[0] == 2 && gPar[0] == 0); }
  // 2) configuração da 0.7.6: Principal no par 1; 6h (posição 1) no par 2, 1d (posição 2) no par 0
  { ConfigDados d; memset(&d, 0, sizeof d);
    strcpy(d.pares[0], "BTCBRL"); strcpy(d.pares[1], "ETHBRL"); strcpy(d.pares[2], "XRPBRL");
    d.parPrincipal = 1; d.graficos = (1 << 1) | (1 << 2); d.parPeriodos = (uint16_t)((2 << 2) | (0 << 4));
    telasDaConfig(d, sims, nP, pS, nG, gPer, gPar);
    CONFERE(nP == 1 && pS[0] == 1 && nG == 2 && gPer[0] == 1 && gPar[0] == 2 && gPer[1] == 2 && gPar[1] == 0); }
  // 3) 0.7.7: 3 pares, 1 dia de cada um; repetidos e inválidos ficam de fora
  { ConfigDados d; memset(&d, 0, sizeof d); d.telasV = 1;
    strcpy(d.pares[0], "BTCBRL"); strcpy(d.pares[1], "ETHBRL"); strcpy(d.pares[2], "XRPBRL");
    d.princ[0] = 1; d.princ[1] = 2; d.princ[2] = 2;                  // o 3º repete o 2º
    d.grafPer[0] = 2; d.grafPar[0] = 0; d.grafPer[1] = 2; d.grafPar[1] = 1; d.grafPer[2] = 2; d.grafPar[2] = 1;
    telasDaConfig(d, sims, nP, pS, nG, gPer, gPar);
    CONFERE(nP == 2 && pS[0] == 0 && pS[1] == 1 && nG == 2 && gPar[0] == 0 && gPar[1] == 1); }
  { ConfigDados d; memset(&d, 0, sizeof d); d.telasV = 1;
    strcpy(d.pares[0], "BTC/BRL"); strcpy(d.pares[2], "SOLBRL");      // inválido na posição 0
    d.princ[0] = 1; d.grafPer[0] = 9; d.grafPer[1] = GRAF_VAZIO; d.grafPer[2] = GRAF_VAZIO;
    telasDaConfig(d, sims, nP, pS, nG, gPer, gPar);
    CONFERE(sims[0][0] == 0 && nP == 1 && pS[0] == 2 && nG == 1 && gPer[0] == PERIODO_PADRAO && gPar[0] == 2); }

  // 4) tabela das rotas: o que fica não muda de posição; o novo ocupa a que saiu; limite de 3
  strcpy(parSim[0], "BTCBRL"); strcpy(parSim[1], "ETHBRL"); strcpy(parSim[2], "XRPBRL");
  { char p[3][TAM_SIMBOLO] = {"XRPBRL", "SOLBRL"}, g[3][TAM_SIMBOLO] = {"XRPBRL"}; uint8_t a[3], b[3];
    CONFERE(novaTabela(p, 2, g, 1, sims, a, b));
    CONFERE(!strcmp(sims[2], "XRPBRL") && a[0] == 2 && b[0] == 2 && !strcmp(sims[a[1]], "SOLBRL") && a[1] != 2); }
  { char p[3][TAM_SIMBOLO] = {"BTCBRL", "ETHBRL", "XRPBRL"}, g[3][TAM_SIMBOLO] = {"SOLBRL"}; uint8_t a[3], b[3];
    CONFERE(!novaTabela(p, 3, g, 1, sims, a, b)); }                   // 4 diferentes
  { char p[3][TAM_SIMBOLO] = {"BTCBRL", "ETHBRL", "XRPBRL"}, g[3][TAM_SIMBOLO] = {"XRPBRL", "BTCBRL", "ETHBRL"}; uint8_t a[3], b[3];
    CONFERE(novaTabela(p, 3, g, 3, sims, a, b) && a[0] == 0 && a[1] == 1 && a[2] == 2 && b[0] == 2 && b[1] == 0 && b[2] == 1); }

  printf(falhas ? "%d FALHA(S)\n" : "teste_telas: tudo certo\n", falhas);
  return falhas != 0;
}
