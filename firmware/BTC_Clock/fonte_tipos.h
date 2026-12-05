// Tipos das fontes geradas por ferramentas/gerar_fontes.py
#pragma once
#include <stdint.h>
#ifdef ARDUINO
#include <pgmspace.h>
#else
#define PROGMEM
#endif

struct GlifoDef {        // 10 bytes, na flash (0.7.6: ofs de 16 bits; eram 12)
  uint16_t cod;          // código Unicode
  int8_t   x, y;         // canto do bitmap em relação à origem (linha de base)
  uint8_t  w, h;         // tamanho do bitmap
  uint16_t av16;         // avanço em 1/16 px
  uint16_t ofs;          // início dos dados comprimidos (byte)
};

struct Face {
  const GlifoDef* g;
  const uint8_t*  d;
  uint8_t n;
  uint8_t tam;
  uint8_t esc;           // 0.7.8: 0 = face própria; senão índice em ESCALAS (face reduzida/ampliada de outra)
};

struct ParFaces { const Face* principal; const Face* menor; };
