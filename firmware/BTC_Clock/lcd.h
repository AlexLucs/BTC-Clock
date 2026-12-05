// lcd.h — driver mínimo da tela ST7789 240x240 do relógio (0.7.8, no lugar da TFT_eSPI, ~6 KB a menos)
//
// Hardware (context.md): HSPI a 40 MHz, SCLK GPIO14, MOSI GPIO13, CS GPIO15, DC GPIO0, RST GPIO2, SPI modo 3.
// Só o que o firmware usa: inicialização pela tabela do original, janela, linhas RGB565 (na ordem nativa
// do tela.cpp: os bytes são trocados ao encher o FIFO), retângulos de uma cor.
//
// Regra (Decisão 94): SPI.begin() + beginTransaction(modo 3) ANTES do pulso de reset. Senão, ao ligar na
// tomada (CPOL ainda em 0), uma borda a mais desloca todos os comandos e a tela fica preta.
#pragma once
#include <Arduino.h>
#include <SPI.h>

namespace lcd {

static const uint8_t PINO_CS = 15, PINO_DC = 0, PINO_RST = 2;

static inline void esperar() { while (SPI1CMD & SPIBUSY) {} }
static inline void csBaixo() { esperar(); GPOC = 1u << PINO_CS; }
static inline void csAlto() { esperar(); GPOS = 1u << PINO_CS; }
static inline void dcComando() { esperar(); GPOC = 1u << PINO_DC; }
static inline void dcDado() { esperar(); GPOS = 1u << PINO_DC; }

// envia n bytes (1..64) que já estão no FIFO (SPI1W0..W15)
static inline void disparar(uint32_t nBytes) {
  SPI1U1 = (SPI1U1 & ~(SPIMMOSI << SPILMOSI)) | (((nBytes * 8 - 1) & SPIMMOSI) << SPILMOSI);
  SPI1CMD |= SPIBUSY;
}

static inline void byte8(uint8_t b) { esperar(); SPI1W0 = b; disparar(1); }

static void comando(uint8_t c) { dcComando(); byte8(c); dcDado(); }

static void janela(int x, int y, int w, int h) {
  uint16_t x1 = (uint16_t)(x + w - 1), y1 = (uint16_t)(y + h - 1);
  comando(0x2A);                           // CASET
  esperar(); SPI1W0 = (uint32_t)(x >> 8) | ((uint32_t)(x & 0xFF) << 8) | ((uint32_t)(x1 >> 8) << 16) | ((uint32_t)(x1 & 0xFF) << 24);
  disparar(4);
  comando(0x2B);                           // RASET
  esperar(); SPI1W0 = (uint32_t)(y >> 8) | ((uint32_t)(y & 0xFF) << 8) | ((uint32_t)(y1 >> 8) << 16) | ((uint32_t)(y1 & 0xFF) << 24);
  disparar(4);
  comando(0x2C);                           // RAMWR
}

static inline uint32_t troca(uint16_t c) { return (uint32_t)((c >> 8) | ((c & 0xFF) << 8)); }

// pixels na ordem nativa (little-endian): o painel espera o byte alto primeiro
static void pixels(const uint16_t* p, int n) {
  while (n > 0) {
    int k = n > 32 ? 32 : n;
    esperar();
    volatile uint32_t* f = &SPI1W0;
    int i = 0;
    for (; i + 1 < k; i += 2) *f++ = troca(p[i]) | (troca(p[i + 1]) << 16);
    if (i < k) *f = troca(p[i]);
    disparar((uint32_t)k * 2);
    p += k; n -= k;
  }
}

static void preencher(int x, int y, int w, int h, uint16_t cor) {
  if (w <= 0 || h <= 0) return;
  csBaixo();
  janela(x, y, w, h);
  uint32_t par = troca(cor) | (troca(cor) << 16);
  uint32_t n = (uint32_t)w * h;
  esperar();
  for (uint8_t i = 0; i < 16; i++) (&SPI1W0)[i] = par;   // o FIFO não muda entre os envios
  while (n) {
    uint32_t k = n > 32 ? 32 : n;
    esperar();
    disparar(k * 2);
    n -= k;
  }
  csAlto();
}

static inline uint16_t cor565(uint8_t r, uint8_t g, uint8_t b) {
  return (uint16_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

// tabela no formato Adafruit (nº de comandos; comando, nº de parâmetros com bit 7 = espera, parâmetros,
// [espera em ms; 255 = 500 ms])
static void iniciar(const uint8_t* tabela) {
  pinMode(PINO_CS, OUTPUT); digitalWrite(PINO_CS, HIGH);
  pinMode(PINO_DC, OUTPUT); digitalWrite(PINO_DC, HIGH);
  pinMode(PINO_RST, OUTPUT); digitalWrite(PINO_RST, HIGH);
  SPI.begin();                             // Decisão 94: modo 3 antes do reset
  SPI.beginTransaction(SPISettings(40000000, MSBFIRST, SPI_MODE3));
  SPI1U &= ~(SPIUMISO | SPIUDUPLEX);       // só envio: nada de leitura em paralelo
  delay(5);
  digitalWrite(PINO_RST, LOW); delay(20);
  digitalWrite(PINO_RST, HIGH); delay(150);
  csBaixo();
  const uint8_t* p = tabela;
  uint8_t n = pgm_read_byte(p++);
  while (n--) {
    uint8_t c = pgm_read_byte(p++), x = pgm_read_byte(p++);
    comando(c);
    for (uint8_t k = x & 0x7F; k; k--) byte8(pgm_read_byte(p++));
    if (x & 0x80) {
      uint8_t ms = pgm_read_byte(p++);
      esperar();
      delay(ms == 255 ? 500 : ms);
    }
  }
  csAlto();
}

}  // namespace lcd
