// Leitor e montador de quadros WebSocket (RFC 6455), sem dependência do Arduino.
// Só o necessário para o stream da Binance: quadros de servidor sem máscara,
// texto/ping/pong/close, carga até WS_MAX_CARGA bytes (o resto é descartado).
#pragma once
#include <stdint.h>
#include <stddef.h>

#define WS_MAX_CARGA 640   // stream combinado: miniTicker ~250 B, vela ~500 B, controle ~60 B

enum : uint8_t { WS_CONT = 0, WS_TEXTO = 1, WS_BIN = 2, WS_CLOSE = 8, WS_PING = 9, WS_PONG = 10 };

typedef void (*WsQuadro)(uint8_t opcode, bool fin, const char* dados, uint16_t n, bool cortado, void* ctx);

struct WsLeitor {
  WsQuadro aoQuadro = nullptr;
  void* ctx = nullptr;
  void reiniciar();
  void alimentar(const uint8_t* p, size_t n);   // aceita qualquer divisão dos bytes
 private:
  uint8_t estado = 0, opcode = 0, fin = 0, mascarado = 0, nCab = 0;
  uint8_t cab[8], mascara[4];
  uint64_t falta = 0;
  uint16_t n = 0;
  bool cortado = false;
  char buf[WS_MAX_CARGA + 1];
  void entregar();
};

// Monta um quadro de cliente (sempre mascarado). Devolve o tamanho ou 0 se não couber.
size_t wsMontar(uint8_t* out, size_t cap, uint8_t opcode, const uint8_t* dados, size_t n, uint32_t mascara);

// base64 da chave do handshake (16 bytes -> 24 caracteres + '\0')
void wsBase64(const uint8_t* in, size_t n, char* out);
