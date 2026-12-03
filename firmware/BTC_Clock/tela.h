// Desenho da tela Principal (equivalente ao render() do btc_tela.py).
// Sem dependência da TFT_eSPI: a saída é uma "Saida" que recebe linhas RGB565,
// o que permite testar o desenho no PC (ferramentas/teste_tela.cpp).
#pragma once
#include <stdint.h>
#include <time.h>

struct Saida {
  virtual void inicio(int x0, int y0, int w, int h) = 0;   // janela da região
  virtual void linha(const uint16_t* px, int w) = 0;       // uma linha, de cima para baixo
  virtual void fim() = 0;
  virtual ~Saida() {}
};

struct EstadoPrincipal {
  bool   temDado;          // já houve cotação válida
  double preco;            // reais
  double variacao;         // % em 24 h ou no dia (0.6.5)
  const char* rotuloVar;   // 0.6.5: "VARIAÇÃO 28/11" (variação no dia); nullptr = "VARIAÇÃO 24H"
  bool   atrasado;         // sem atualização confirmada além do limite
  uint16_t minutosAtraso;
  bool   temHora;          // NTP sincronizado
  struct tm quando;        // hora local do rodapé
  // 0.7.6: par (nullptr = "BTC/BRL", "R$", "B"); casas decimais do preço (pares.h, casasPreco)
  const char* par;         // "ETH/BRL"
  const char* prefixo;     // "R$", "US$", "€" ou "" (sem prefixo)
  char   inicial;          // letra do logo
  uint8_t casas;
};

// Regiões (desenhadas só quando mudam)
enum : uint8_t { REG_CAB = 1, REG_PAINEL = 2, REG_PRECO = 4, REG_RODAPE = 8, REG_TUDO = 15 };

// Textos que decidem se cada região mudou (o firmware compara com o último desenho)
struct ChavesPrincipal {
  char painel[48];
  char preco[24];
  char rodape[32];
};

void principalChaves(const EstadoPrincipal& e, ChavesPrincipal& k);
void principalDesenhar(Saida& s, const EstadoPrincipal& e, uint8_t regioes);

// ---------------------------------------------------------------------------
// Tela Gráfico (velas)
// ---------------------------------------------------------------------------
struct Vela { uint32_t t; float o, h, l, c; };   // t: abertura (s, UTC)

struct EstadoGrafico {
  const Vela* velas;
  uint8_t  n;            // velas disponíveis (a última é a corrente)
  uint8_t  nMax;         // velas do período (o gráfico reserva o espaço de todas)
  uint32_t intervaloS;   // duração de cada vela
  const char* rotulo;    // ex.: "24 H · VELAS DE 1 H"
  bool     temDado;      // preço atual do miniTicker
  double   preco;
  bool     atrasado;
  uint16_t minutosAtraso;
  int32_t  fusoS;        // -3 h
  // 0.7.6: par (nullptr = BTC/BRL, sem nome no rótulo); casas decimais do preço
  const char* par;
  const char* prefixo;
  char     inicial;
  uint8_t  casas;
};

// 0.7.6: preço com separador de milhar e casas decimais ("3.123,4"); usado também pelo status
void precoBR(double v, uint8_t casas, char* out, size_t n);

void graficoChave(const EstadoGrafico& e, char* out, size_t n);   // muda quando o desenho mudaria
void graficoDesenhar(Saida& s, const EstadoGrafico& e);

// ---------------------------------------------------------------------------
// Telas de sistema
// ---------------------------------------------------------------------------
// Partida: logo "B" grande, uma linha (ex.: "Conectando a MinhaRede") e a versão no canto.
void partidaDesenhar(Saida& s, const char* linha, const char* versao);
// 0.7.2: faixa escura de y0 a y1 com um texto centralizado (nullptr = só a faixa), na passada da proteção
void faixaDesenhar(Saida& s, int y0, int y1, const char* texto);
// Logo "B" grande com até 3 linhas (l2 e l3 podem ser nullptr): ex.: relógio em configuração.
void logoDesenhar(Saida& s, const char* l1, const char* l2, const char* l3, const char* versao);

// Sem Wi-Fi: como entrar na rede de configuração do relógio.
struct EstadoSemWifi {
  const char* rede;      // rede que não conectou ("" = nenhuma)
  const char* apNome;    // rede de configuração (WPA2)
  const char* apSenha;
  const char* apIp;
  const char* versao;
  uint16_t proximaS;     // segundos até a próxima tentativa (0 = tentando agora)
};
bool senhaCabeNaTela(const char* senha);
// 0.6.9: "Acesse <IP>", "Usuário: admin", (em branco), "Senha: <senha>"
void acessoDesenhar(Saida& s, const char* acesse, const char* usuario, const char* senha, const char* versao);   // cabe inteira, sem "...", nas telas de emergência
void semWifiDesenhar(Saida& s, const EstadoSemWifi& e, bool tudo);   // tudo=false: só a contagem
