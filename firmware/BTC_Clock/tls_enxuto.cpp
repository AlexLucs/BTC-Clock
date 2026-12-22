// SPDX-License-Identifier: LGPL-2.1-or-later (baseado no WiFiClientSecure do core ESP8266; ver TERCEIROS.md)
// Cliente TLS enxuto (ver tls_enxuto.h). O laço de E/S segue o do WiFiClientSecure do core 3.1.2
// (_run_until, copiado do ssl_io.c da BearSSL), com as mesmas chamadas pela pilha separada.
#include "tls_enxuto.h"
#include <string.h>
#include <stdlib.h>

#ifdef TESTE_PC
// plataforma_pc.h: millis, optimistic_yield, aleatorio, PSTR/strncpy_P e as funções "thunk" diretas
#else
#include <StackThunk.h>
// Funções que rodam a BearSSL na pilha própria de 6 KB do core (StackThunk). O core define as mesmas
// no BearSSLHelpers.cpp, mas junto da verificação de assinatura de firmware: usá-las de lá trazia
// ECDSA e a curva genérica (~10 KB). Geradas aqui, só estas entram.
make_stack_thunk(br_ssl_engine_recvapp_ack);
make_stack_thunk(br_ssl_engine_recvapp_buf);
make_stack_thunk(br_ssl_engine_recvrec_ack);
make_stack_thunk(br_ssl_engine_recvrec_buf);
make_stack_thunk(br_ssl_engine_sendapp_ack);
make_stack_thunk(br_ssl_engine_sendapp_buf);
make_stack_thunk(br_ssl_engine_sendrec_ack);
make_stack_thunk(br_ssl_engine_sendrec_buf);
extern "C" {
unsigned char* thunk_br_ssl_engine_recvapp_buf(const br_ssl_engine_context* cc, size_t* len);
void thunk_br_ssl_engine_recvapp_ack(br_ssl_engine_context* cc, size_t len);
unsigned char* thunk_br_ssl_engine_recvrec_buf(const br_ssl_engine_context* cc, size_t* len);
void thunk_br_ssl_engine_recvrec_ack(br_ssl_engine_context* cc, size_t len);
unsigned char* thunk_br_ssl_engine_sendapp_buf(const br_ssl_engine_context* cc, size_t* len);
void thunk_br_ssl_engine_sendapp_ack(br_ssl_engine_context* cc, size_t len);
unsigned char* thunk_br_ssl_engine_sendrec_buf(const br_ssl_engine_context* cc, size_t* len);
void thunk_br_ssl_engine_sendrec_ack(br_ssl_engine_context* cc, size_t len);
}
static inline uint32_t aleatorio() { return ESP.random(); }
#endif

// ---------------------------------------------------------------------------
// Curvas: só P-256 (0.7.8: a X25519 saiu, ~3 KB; a Binance e o GitHub aceitam P-256)
// ---------------------------------------------------------------------------
static inline const br_ec_impl* ecDe(int) { return &br_ec_p256_m15; }
static const unsigned char* ecGerador(int c, size_t* n) { return ecDe(c)->generator(c, n); }
static const unsigned char* ecOrdem(int c, size_t* n) { return ecDe(c)->order(c, n); }
static size_t ecXoff(int c, size_t* n) { return ecDe(c)->xoff(c, n); }
static uint32_t ecMul(unsigned char* G, size_t Glen, const unsigned char* x, size_t xlen, int c) {
  return ecDe(c)->mul(G, Glen, x, xlen, c);
}
static size_t ecMulgen(unsigned char* R, const unsigned char* x, size_t xlen, int c) {
  return ecDe(c)->mulgen(R, x, xlen, c);
}
static uint32_t ecMuladd(unsigned char* A, const unsigned char* B, size_t len, const unsigned char* x, size_t xlen,
                         const unsigned char* y, size_t ylen, int c) {
  return ecDe(c)->muladd(A, B, len, x, xlen, y, ylen, c);
}
static const br_ec_impl EC_ENXUTO = {
  (uint32_t)(1u << BR_EC_secp256r1),
  ecGerador, ecOrdem, ecXoff, ecMul, ecMulgen, ecMuladd
};

static const uint16_t SUITES[] = {BR_TLS_ECDHE_RSA_WITH_AES_128_GCM_SHA256};

// ---------------------------------------------------------------------------
// "Validador" X.509 inseguro: lê só a chave pública do primeiro certificado (como o setInsecure)
// ---------------------------------------------------------------------------
struct X509Inseguro {
  const br_x509_class* vtable;
  bool feito;
  br_x509_decoder_context dc;
};
static void xIniciaCadeia(const br_x509_class** ctx, const char*) {
  X509Inseguro* x = (X509Inseguro*)ctx;
  br_x509_decoder_init(&x->dc, nullptr, nullptr, nullptr, nullptr);
  x->feito = false;
}
static void xIniciaCert(const br_x509_class**, uint32_t) {}
static void xAcrescenta(const br_x509_class** ctx, const unsigned char* b, size_t n) {
  X509Inseguro* x = (X509Inseguro*)ctx;
  if (!x->feito) br_x509_decoder_push(&x->dc, b, n);
}
static void xFimCert(const br_x509_class** ctx) { ((X509Inseguro*)ctx)->feito = true; }
static unsigned xFimCadeia(const br_x509_class** ctx) {
  X509Inseguro* x = (X509Inseguro*)ctx;
  if (!x->feito) return BR_ERR_X509_EMPTY_CHAIN;
  return (unsigned)br_x509_decoder_last_error(&x->dc);   // 0 = chave lida
}
static const br_x509_pkey* xChave(const br_x509_class* const* ctx, unsigned* usos) {
  if (usos) *usos = BR_KEYTYPE_KEYX | BR_KEYTYPE_SIGN;
  return br_x509_decoder_get_pkey(&((X509Inseguro*)ctx)->dc);
}
static const br_x509_class X509_INSEGURO = {
  sizeof(X509Inseguro), xIniciaCadeia, xIniciaCert, xAcrescenta, xFimCert, xFimCadeia, xChave
};

// ---------------------------------------------------------------------------
// 0.5.9: contexto e buffers do nível de 4 KB fixos na RAM (nunca no heap). Criados e liberados a cada
// conexão, os 8,4 KB caíam em lugares diferentes do heap e deixavam buracos entre blocos pequenos que
// ficavam (fragmentação de 20–39% depois de algumas reconexões). Uma conexão por vez: um conjunto basta.
// Só um nível maior (6, 8 ou 16 KB) usa o heap, e só enquanto a conexão dura.
alignas(8) static uint8_t g_sc[sizeof(br_ssl_client_context)];
alignas(8) static uint8_t g_ibuf[4096 + 325];
alignas(8) static uint8_t g_obuf[512 + 85];

void TlsEnxuto::liberar() {
  if (sc && !erroFinal) erroFinal = br_ssl_engine_last_error(eng());
  if (ibufHeap) free(ibuf);
  if (obufHeap) free(obuf);
  free(xc);
  ibufHeap = obufHeap = false;
  ibuf = obuf = nullptr; xc = nullptr; sc = nullptr;
  appBuf = nullptr; appLen = 0;
  pronto = false;
#ifndef TESTE_PC
  if (comPilha) stack_thunk_del_ref();     // a pilha de 6 KB só existe com conexão aberta
#endif
  comPilha = false;
}

void (*TlsEnxuto::aoEsperar)() = nullptr;   // 0.7.2

void TlsEnxuto::reservarPilha() {
#ifndef TESTE_PC
  static bool feito = false;
  if (!feito) { stack_thunk_add_ref(); feito = true; }
#endif
}

void TlsEnxuto::stop() {
  // 0.5.9: abort (RST) em vez do fechamento normal: sem a espera TIME_WAIT, a estrutura da conexão no
  // lwIP (no heap) é liberada na hora em vez de ficar ~2 min no meio dos blocos da conexão seguinte
  tcp.abort();
  liberar();
}

bool TlsEnxuto::connect(const IPAddress& ip, uint16_t porta, const char* sni) {
  stop();
  erroFinal = 0;
  nCab = 0; restaReg = 0; regUltimo = regMaior = 0;
  tcp.setTimeout(4000);                    // 0.8.8: só para abrir (o padrão do core, 5 s, parava o loop por mais tempo)
  bool abriu = tcp.connect(ip, porta);
  tcp.setTimeout(5000);
  if (!abriu) { erroFinal = TLS_ERR_TCP; return false; }
  // Ordem pensada para o heap: o validador X.509, liberado logo depois do handshake, vem por último;
  // assim o espaço dele volta junto ao livre do fim, sem deixar buraco entre os blocos da conexão.
  sc = (br_ssl_client_context*)g_sc;
  ibufHeap = rxTam > sizeof g_ibuf;
  ibuf = ibufHeap ? (uint8_t*)malloc(rxTam) : g_ibuf;
  obufHeap = txTam > sizeof g_obuf;
  obuf = obufHeap ? (uint8_t*)malloc(txTam) : g_obuf;
  xc = (X509Inseguro*)malloc(sizeof(X509Inseguro));
  if (!xc || !ibuf || !obuf) { erroFinal = TLS_ERR_MEMORIA; tcp.abort(); liberar(); return false; }
#ifndef TESTE_PC
  stack_thunk_add_ref();
#endif
  comPilha = true;

  br_ssl_client_zero(sc);
  br_ssl_engine_context* e = eng();
  br_ssl_engine_set_versions(e, BR_TLS12, BR_TLS12);
  br_ssl_engine_set_suites(e, SUITES, sizeof SUITES / sizeof SUITES[0]);
  br_ssl_engine_set_hash(e, br_sha256_ID, &br_sha256_vtable);
  br_ssl_engine_set_prf_sha256(e, &br_tls12_sha256_prf);
  br_ssl_engine_set_rsavrfy(e, &br_rsa_i15_pkcs1_vrfy);
  br_ssl_engine_set_ec(e, &EC_ENXUTO);
  br_ssl_engine_set_aes_ctr(e, &br_aes_ct_ctr_vtable);
  br_ssl_engine_set_ghash(e, &br_ghash_ctmul32);
  br_ssl_engine_set_gcm(e, &br_sslrec_in_gcm_vtable, &br_sslrec_out_gcm_vtable);
  memset(xc, 0, sizeof *xc);
  xc->vtable = &X509_INSEGURO;
  br_ssl_engine_set_x509(e, &xc->vtable);
  br_ssl_engine_set_buffers_bidi(e, ibuf, rxTam, obuf, txTam);
  br_ssl_engine_add_flags(e, BR_OPT_NO_RENEGOTIATION);   // o validador é liberado depois do handshake
  uint32_t ent[8];
  for (auto& v : ent) v = aleatorio();                      // gerador de hardware (além do da BearSSL)
  br_ssl_engine_inject_entropy(e, ent, sizeof ent);
  if (!br_ssl_client_reset(sc, sni, 0)) { tcp.abort(); liberar(); return false; }

  while (!pronto) {                          // handshake
    if (rodar(BR_SSL_SENDAPP, true) < 0) break;
    if (br_ssl_engine_current_state(e) & BR_SSL_SENDAPP) pronto = true;
    optimistic_yield(1000);
    if (aoEsperar) aoEsperar();
  }
  if (!pronto) {
    if (!br_ssl_engine_last_error(e) && !erroFinal) erroFinal = tcp.connected() ? TLS_ERR_PRAZO : TLS_ERR_FECHADA;
    tcp.abort();
    liberar();
    return false;
  }
  free(xc); xc = nullptr;                    // o validador só serve ao handshake
  return true;
}

// Separa o fluxo recebido em registros TLS (5 bytes de cabeçalho + conteúdo), só para medir
void TlsEnxuto::observar(const uint8_t* p, size_t n) {
  while (n) {
    if (restaReg) {
      size_t k = n < restaReg ? n : restaReg;
      restaReg -= k; p += k; n -= k;
      continue;
    }
    cab[nCab++] = *p++; n--;
    if (nCab == 5) {
      nCab = 0;
      regUltimo = (uint16_t)((cab[3] << 8) | cab[4]);
      if (regUltimo > regMaior) regMaior = regUltimo;
      restaReg = regUltimo;
    }
  }
}

// Roda a máquina da BearSSL até o estado alvo (SENDAPP e/ou RECVAPP): 0 = chegou, -1 = erro
int TlsEnxuto::rodar(unsigned alvo, bool bloquear) {
  if (!sc) return -1;
  br_ssl_engine_context* e = eng();
  uint32_t t0 = millis();
  for (int semTrabalho = 0; bloquear || semTrabalho < 2;) {
    optimistic_yield(100);
    if (aoEsperar) aoEsperar();
    if (millis() - t0 > prazoMs) { if (!erroFinal) erroFinal = TLS_ERR_PRAZO; return -1; }
    unsigned st = br_ssl_engine_current_state(e);
    if (st & BR_SSL_CLOSED) return -1;
    if (!tcp.connected() && !tcp.available()) return (st & alvo) ? 0 : -1;
    if (st & BR_SSL_SENDREC) {               // há registro a enviar: tem prioridade
      size_t len;
      unsigned char* b = thunk_br_ssl_engine_sendrec_buf(e, &len);
      if (!bloquear) {
        size_t livre = tcp.availableForWrite();
        if (len > livre) len = livre;
        if (!len) { semTrabalho++; continue; }
      }
      int w = (int)tcp.write(b, len);
      if (w <= 0) return -1;
      bytesTx += (unsigned)w;
      thunk_br_ssl_engine_sendrec_ack(e, (size_t)w);
      semTrabalho = 0;
      continue;
    }
    if (st & alvo) return 0;
    if (st & BR_SSL_RECVAPP) return -1;      // quer escrever com dados por ler: não acontece aqui
    if ((st & BR_SSL_RECVREC) && tcp.available()) {
      size_t len;
      unsigned char* b = thunk_br_ssl_engine_recvrec_buf(e, &len);
      int r = tcp.read(b, len);
      if (r < 0) return -1;
      if (r > 0) {
        bytesRx += (unsigned)r;
        observar(b, (size_t)r);
        thunk_br_ssl_engine_recvrec_ack(e, (size_t)r);
        semTrabalho = 0;
        continue;
      }
    }
    br_ssl_engine_flush(e, 0);
    semTrabalho++;
  }
  return -1;
}

bool TlsEnxuto::motorOk() {
  return sc && pronto && tcp.connected() && br_ssl_engine_current_state(eng()) != BR_SSL_CLOSED;
}

int TlsEnxuto::poll() {
  if (appBuf) return (int)appLen;
  if (!sc || !pronto || rodar(BR_SSL_RECVAPP, false) < 0) return 0;
  unsigned st = br_ssl_engine_current_state(eng());
  if (st == BR_SSL_CLOSED) return 0;
  if (st & BR_SSL_RECVAPP) {
    appBuf = thunk_br_ssl_engine_recvapp_buf(eng(), &appLen);
    return (int)appLen;
  }
  return 0;
}

int TlsEnxuto::available() { return poll(); }

bool TlsEnxuto::connected() {
  if (!motorOk()) return poll() > 0;        // pode ter sobrado dado já decifrado
  return true;
}

int TlsEnxuto::read(uint8_t* b, size_t n) {
  if (!sc || !pronto) return -1;
  int d = poll();
  if (!d) return motorOk() ? 0 : -1;
  size_t k = appLen < n ? appLen : n;
  memcpy(b, appBuf, k);
  thunk_br_ssl_engine_recvapp_ack(eng(), k);
  appBuf = nullptr; appLen = 0;
  return (int)k;
}

int TlsEnxuto::read() {
  uint8_t c;
  return read(&c, 1) == 1 ? c : -1;
}

size_t TlsEnxuto::write(const uint8_t* b, size_t n) {
  size_t enviados = 0;
  if (!n || !motorOk()) return 0;
  while (n) {
    if (enviados) optimistic_yield(1000);
    if (rodar(BR_SSL_SENDAPP, true) < 0) break;
    if (!(br_ssl_engine_current_state(eng()) & BR_SSL_SENDAPP)) break;
    size_t cap;
    unsigned char* dst = thunk_br_ssl_engine_sendapp_buf(eng(), &cap);
    size_t k = n < cap ? n : cap;
    memcpy(dst, b, k);
    thunk_br_ssl_engine_sendapp_ack(eng(), k);
    br_ssl_engine_flush(eng(), 0);
    if (rodar(BR_SSL_SENDAPP, true) < 0) { enviados += k; break; }   // envia o registro já
    b += k; n -= k; enviados += k;
  }
  return enviados;
}

int TlsEnxuto::getLastSSLError(char* texto, size_t n) const {
  int c = sc ? br_ssl_engine_last_error(&sc->eng) : erroFinal;
  if (!c) c = erroFinal;
  if (texto && n) {
    const char* t;
    switch (c) {
      case 0: t = PSTR("sem erro"); break;
      case TLS_ERR_MEMORIA: t = PSTR("sem memória"); break;
      case TLS_ERR_TCP: t = PSTR("TCP não conectou"); break;
      case TLS_ERR_PRAZO: t = PSTR("prazo esgotado"); break;
      case TLS_ERR_FECHADA: t = PSTR("servidor fechou"); break;
      case BR_ERR_TOO_LARGE: t = PSTR("registro maior que o buffer"); break;
      case BR_ERR_BAD_MAC: t = PSTR("MAC inválido"); break;
      case BR_ERR_BAD_CIPHER_SUITE: t = PSTR("cifra recusada"); break;
      case BR_ERR_INVALID_ALGORITHM: t = PSTR("algoritmo não suportado"); break;
      case BR_ERR_BAD_SIGNATURE: t = PSTR("assinatura inválida"); break;
      case BR_ERR_UNSUPPORTED_VERSION: case BR_ERR_BAD_VERSION: t = PSTR("versão TLS"); break;
      case BR_ERR_IO: t = PSTR("E/S"); break;
      default: t = c >= BR_ERR_SEND_FATAL_ALERT ? PSTR("alerta enviado") : c >= BR_ERR_RECV_FATAL_ALERT ? PSTR("alerta recebido")
                   : c >= 32 ? PSTR("certificado") : PSTR("protocolo");
    }
    strncpy_P(texto, t, n - 1);
    texto[n - 1] = 0;
  }
  return c;
}
