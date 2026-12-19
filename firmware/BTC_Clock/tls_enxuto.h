// SPDX-License-Identifier: LGPL-2.1-or-later (baseado no WiFiClientSecure do core ESP8266; ver TERCEIROS.md)
// Cliente TLS enxuto (0.5.0): a BearSSL do core chamada direto, só com o que a Binance usa.
//
// Medido em 24/11/2026 (ferramentas/medir_binance.py): os quatro servidores (data-api e
// data-stream.binance.vision, api.binance.com e stream.binance.com) têm certificado RSA e negociam
// ECDHE-RSA-AES128-GCM-SHA256; o stream.binance.com só aceita AES-GCM. Então este cliente oferece só
// essa cifra, TLS 1.2, curvas P-256 e X25519 e SHA-256. Ficam de fora AES-CBC/CCM, DES, ChaCha20,
// ECDSA, SHA-384/512, as curvas P-384/P-521 e o validador X.509 completo (~30 KB de flash).
//
// Como no WiFiClientSecure com setInsecure(), o certificado NÃO é verificado (dado público); só a
// chave do servidor é lida, para conferir a assinatura da troca de chaves.
//
// Diagnóstico próprio: o tamanho de cada registro TLS recebido é observado no fluxo; quando a
// BearSSL recusa um registro grande demais (erro 6), registroRecusado() diz o tamanho exato.
//
// A interface imita a parte do WiFiClientSecure que o firmware usa. Testado no PC contra um servidor
// TLS 1.2 (ferramentas/teste_tls.cpp, com a mesma BearSSL compilada para o PC).
#pragma once
#include <stdint.h>
#include <stddef.h>
#ifdef TESTE_PC
#include "ferramentas/plataforma_pc.h"
#else
#include <ESP8266WiFi.h>
#endif
#include <bearssl/bearssl.h>

#define TLS_ERR_MEMORIA  (-1)   // sem heap para os buffers ou o contexto
#define TLS_ERR_TCP      (-2)   // a conexão TCP não abriu
#define TLS_ERR_PRAZO    (-3)   // prazo esgotado
#define TLS_ERR_FECHADA  (-4)   // o servidor fechou a conexão durante o handshake

class TlsEnxuto {
 public:
  // 0.6.0: bytes que passaram pela conexão TCP desde a partida (TLS inteiro, sem cabeçalhos TCP/IP)
  uint64_t bytesRx = 0, bytesTx = 0;
  // 0.7.2: chamado nas esperas pela rede (handshake e leitura), para a tela continuar viva (passada da
  // proteção com "Procurando atualizações"). nullptr = nada.
  static void (*aoEsperar)();
  // Tamanhos de dados, como no core: a BearSSL precisa de mais 325 B na recepção (cabeçalho, MAC,
  // enchimento) e 85 B no envio; somados aqui. Um registro de N B cabe se N + 5 <= rx + 325.
  void setBufferSizes(uint16_t rx, uint16_t tx) {
    rxTam = (uint16_t)((rx < 512 ? 512 : rx > 16384 ? 16384 : rx) + 325);
    txTam = (uint16_t)((tx < 512 ? 512 : tx > 16384 ? 16384 : tx) + 85);
  }
  void setTimeout(uint32_t ms) { prazoMs = ms; }
  // Reserva a pilha de 6 KB da BearSSL para sempre (chamar no começo do setup). Sem isso ela é criada
  // e liberada a cada conexão, o que fragmentava o heap (0.5.0: 30%).
  void reservarPilha();
  bool connect(const IPAddress& ip, uint16_t porta, const char* sni);
  size_t write(const uint8_t* b, size_t n);
  int read();
  int read(uint8_t* b, size_t n);
  int available();
  bool connected();
  void stop();
  // Código do último erro (BearSSL: 1..; 256+ alerta recebido; 512+ alerta enviado; negativos: TLS_ERR_*)
  // e um texto curto. Vale depois do stop(), até a próxima conexão.
  int getLastSSLError(char* texto = nullptr, size_t n = 0) const;
  // Diagnóstico dos registros TLS desta conexão
  uint16_t maiorRegistro() const { return regMaior; }
  uint16_t registroRecusado() const { return getLastSSLError() == BR_ERR_TOO_LARGE ? regUltimo : 0; }

 private:
  WiFiClient tcp;
  br_ssl_client_context* sc = nullptr;
  struct X509Inseguro* xc = nullptr;
  uint8_t* ibuf = nullptr;
  uint8_t* obuf = nullptr;
  bool ibufHeap = false, obufHeap = false;   // 0.5.9: só os níveis acima de 4 KB vêm do heap
  uint16_t rxTam = 4096 + 325, txTam = 512 + 85;
  uint32_t prazoMs = 6000;
  bool pronto = false, comPilha = false;
  int erroFinal = 0;
  const uint8_t* appBuf = nullptr;
  size_t appLen = 0;
  uint8_t cab[5], nCab = 0;          // cabeçalho do registro em curso (observado no fluxo)
  uint32_t restaReg = 0;
  uint16_t regUltimo = 0, regMaior = 0;

  br_ssl_engine_context* eng() { return &sc->eng; }
  int rodar(unsigned alvo, bool bloquear);
  int poll();
  bool motorOk();
  void observar(const uint8_t* p, size_t n);
  void liberar();
};
