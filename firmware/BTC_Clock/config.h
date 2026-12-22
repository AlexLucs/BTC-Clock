// Configuração salva do BTC Clock, no setor da EEPROM do firmware original.
//
// O setor tem 4 KB (0x3FB000). O original usa só os primeiros 512 B (EEPROM.begin(512)):
// o BTC Clock não toca neles, a não ser para regravá-los idênticos quando precisa apagar o setor.
// A configuração fica em 12 posições de 256 B a partir de 1024. Cada "Salvar" grava a próxima
// posição livre (sem apagar nada); só quando as 12 estão usadas o setor é apagado (os 512 B do
// original são lidos antes e regravados) e a gravação recomeça na primeira. Vale a posição
// válida (assinatura + CRC) com o maior número de sequência.
//
// Atenção: se o firmware original voltar e salvar algo na EEPROM, ele apaga o setor inteiro;
// o BTC Clock então volta aos padrões (as credenciais e dados do original nunca são afetados).
//
// Sem Arduino: a flash chega por FlashOps (testado no PC com um setor simulado).
#pragma once
#include <stdint.h>
#include <stddef.h>

#define CFG_SETOR      0x3FB000UL   // endereço do setor (layout 4M3M)
#define CFG_ORIGINAL   512          // bytes do original, preservados
#define CFG_INICIO     1024
#define CFG_TAM_SLOT   256
#define CFG_SLOTS      12           // (4096 - 1024) / 256
#define CFG_MAGIA      0x42504453UL // "SDPB"
#define CFG_VERSAO     1

struct ConfigDados {
  uint8_t  ligaPrincipal, ligaGrafico;
  uint16_t durPrincipalS, durGraficoS;
  uint8_t  periodo, brilho;
  uint8_t  senhaNaoVista;           // 0.4.6: senha gerada que ninguém viu (tela até o 1º login); era o modo REST
  uint8_t  livre2;                  // era o servidor REST (0.4.0): mantido para não mudar o formato
  uint16_t livre3;                  // era o intervalo do REST
  uint8_t  cpuMhz;                  // 0.4.6: 160 = 160 MHz; outro valor = 80 (era a escolha da inicialização da tela)
  uint8_t  protecao;                // proteção de tela ligada
  uint16_t protecaoMin;             // intervalo (min)
  uint8_t  protecaoS;               // duração da passada (s)
  char     senha[33];               // senha da web e da OTA
  char     ssid[33];                // Wi-Fi configurado pela web ("" = usar o do SDK/original)
  char     wifiSenha[65];
  uint32_t salvaT;                  // quando foi salva (s desde 1970; 0 = sem hora) — desde a 0.4.4
  uint32_t wifiTrocaT;              // última troca de Wi-Fi pela página (0 = nenhuma) — desde a 0.4.4
  uint32_t dnsIp;                   // 0.5.3: DNS principal (0 = padrão, 9.9.9.9); como o uint32_t do IPAddress
  uint8_t  wsServidor;              // 0.5.3: WebSocket preferido (índice; 0 = padrão)
  uint8_t  histServidor;            // 0.5.3: histórico preferido (índice; 0 = padrão)
  uint8_t  graficos;                // 0.6.5: períodos marcados (bit = posição em PERIODOS; 0 = só "periodo")
  uint8_t  opcoes;                  // 0.6.5: CFG_OP_* (era reserva, zerada)
  // 0.7.6: pares da Binance (até 3 diferentes). Tabela de símbolos ("" = livre; tudo vazio = BTCBRL) e a
  // posição de cada tela: parPrincipal e 2 bits por período em parPeriodos (bit 2·i = PERIODOS[i]).
  // Zerados nas configurações antigas: tudo BTCBRL. O tamanho do registro (256 B) e a versão não mudam.
  char     pares[3][16];
  uint8_t  parPrincipal;
  uint16_t parPeriodos;
  // 0.7.7: até 3 pares na Principal (posição + 1; 0 = vazio) e até 3 gráficos livres (período + par).
  // telasV = 1: estes campos valem; 0 (configuração da 0.7.6 ou anterior): vale o formato antigo acima, que
  // continua gravado (o 1º par da Principal e um par por período) para quem voltar a uma versão anterior.
  uint8_t  telasV;
  uint8_t  princ[3];
  uint8_t  grafPer[3];
  uint8_t  grafPar[3];
  // 0.8.3: última verificação de atualização que respondeu (s desde 1970; 0 = nenhuma) e a versão publicada
  // que ela encontrou (x, y, z; 0.0.0 = nenhuma). Guardadas para sobreviver à falta de energia (a RTC se
  // perde). Ocupam bytes que eram reserva, zerados: configurações antigas leem "nunca verificou".
  uint32_t atuVerifT;
  uint8_t  atuVer[3];
};                                  // (os campos novos ocupam bytes que eram reserva, zerados: configs antigas valem)

#define CFG_OP_VAR_DIA     1      // 0.6.5: Principal com a variação no dia (desde 00:00 local)
#define CFG_OP_INTERCALAR  2      // 0.6.5: Principal entre os gráficos (P, G1, P, G2...)
#define CFG_OP_SEM_VERIFICAR 4    // 0.7.2: verificação de atualização DESLIGADA (0 = ligada, o padrão)
#define CFG_OP_ATU_AUTO    8      // 0.7.2: atualização automática (versão nova instalada entre 02:00 e 05:00)
#define CFG_OP_CANAL_TESTE 16     // 0.7.2: sem efeito desde a 0.8.0 (o canal é a variante); reservado: já pode estar gravado

struct Config {
  uint32_t magia;
  uint32_t seq;                     // aumenta a cada gravação
  uint16_t versao, tamanho;
  ConfigDados d;
  uint8_t  reserva[CFG_TAM_SLOT - 12 - sizeof(ConfigDados) - 4];   // 12 = magia + seq + versao + tamanho
  uint32_t crc;                     // CRC-32 de tudo antes dele
};
static_assert(sizeof(Config) == CFG_TAM_SLOT, "Config deve ter 256 B");
static_assert(sizeof(ConfigDados) <= CFG_TAM_SLOT - 16, "ConfigDados não cabe na posição");

struct FlashOps {
  bool (*ler)(uint32_t endereco, uint32_t* buf, size_t n);         // n múltiplo de 4
  bool (*gravar)(uint32_t endereco, const uint32_t* buf, size_t n);
  bool (*apagar)(uint32_t setor);                                   // nº do setor (endereço / 4096)
};

enum CfgResultado : uint8_t { CFG_OK, CFG_SEM_MEMORIA, CFG_ERRO_LER, CFG_ERRO_APAGAR, CFG_ERRO_GRAVAR,
                              CFG_ERRO_CONFERIR, CFG_ERRO_ORIGINAL };

uint32_t cfgCrc(const void* p, size_t n);
// Lê a configuração válida mais recente. false = nenhuma (usar os padrões). slot = posição usada.
bool cfgCarregar(const FlashOps& f, Config& c, int8_t& slot);
// Grava c.d (preenche magia, seq, crc). seqAtual = seq da configuração carregada (0 se nenhuma).
// apagou = true se precisou apagar o setor (a cada 12 gravações).
// forcarApagar (0.6.9): apaga o setor (preservando o original) mesmo com posições livres; usado para
// limpar o registro de partidas quando ele enche.
CfgResultado cfgSalvar(const FlashOps& f, Config& c, uint32_t seqAtual, int8_t& slot, bool& apagou,
                       bool forcarApagar = false);
// Apaga todas as posições do BTC Clock (volta aos padrões), preservando os 512 B do original.
CfgResultado cfgApagarTudo(const FlashOps& f);
// Apaga o setor e regrava os 512 B do original (conferidos). Apaga também as posições e as partidas.
CfgResultado cfgApagarPreservando(const FlashOps& f);
const char* cfgTexto(CfgResultado r);

// 0.6.9: registro de partidas nos bytes 512-1023 (livres entre o original e as posições), 1 byte por
// partida, gravado sem apagar o setor (NOR: gravar só zera bits). Serve para saber se a partida
// anterior durou menos de 10 s (desligada da tomada logo depois de ligar: mostrar a senha na tela).
#define CFG_PARTIDAS_INI  CFG_ORIGINAL
#define CFG_PARTIDAS_N    (CFG_INICIO - CFG_ORIGINAL)   // 512 partidas por apagamento do setor
enum : uint8_t { PART_LIVRE = 0xFF, PART_INICIO = 0x7F, PART_10S = 0x3F };
// livre = 1ª posição livre (-1 = região cheia); anterior = estado da última partida registrada
// (PART_LIVRE se nenhuma). false = erro de leitura.
bool cfgPartidaLer(const FlashOps& f, int16_t& livre, uint8_t& anterior);
// Grava o estado (PART_INICIO ou PART_10S) da posição idx e confere.
bool cfgPartidaMarcar(const FlashOps& f, int16_t idx, uint8_t estado);
