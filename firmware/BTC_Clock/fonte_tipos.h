// Tipos das fontes geradas por ferramentas/gerar_fontes.py
#pragma once
#include <stdint.h>
#ifdef ARDUINO
#include <pgmspace.h>
#else
#define PROGMEM
#endif

struct GlifoDef {        // 12 bytes, na flash
  uint16_t cod;          // código Unicode
  int8_t   x, y;         // canto do bitmap em relação à origem (linha de base)
  uint8_t  w, h;         // tamanho do bitmap
  uint16_t av16;         // avanço em 1/16 px
  uint32_t ofs;          // início dos dados comprimidos
};

struct Face {
  const GlifoDef* g;
  const uint8_t*  d;
  uint8_t n;
  uint8_t tam;
};

struct ParFaces { const Face* principal; const Face* menor; };
