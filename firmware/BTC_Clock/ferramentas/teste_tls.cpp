// Teste do cliente TLS enxuto (tls_enxuto.cpp) no PC, contra servidores TLS 1.2 do Python/OpenSSL
// (servidor_tls_teste.py). A BearSSL é a mesma do core 3.1.2 (bearssl-esp8266 b024386), compilada
// para o PC. Uso: ver ferramentas/teste_tls.sh
#include "../tls_enxuto.h"
#include <stdio.h>
#include <string>

static int falhas = 0;
static void ok(bool c, const char* m) { printf("  %-62s %s\n", m, c ? "ok" : "FALHOU"); if (!c) falhas++; }

// GET com keep-alive; devolve o corpo (Content-Length) ou "" em erro
static std::string pedir(TlsEnxuto& t, int bytes) {
  char req[160];
  int n = snprintf(req, sizeof req, "GET /%d HTTP/1.1\r\nHost: teste\r\nConnection: keep-alive\r\n\r\n", bytes);
  if (t.write((const uint8_t*)req, n) != (size_t)n) return "";
  std::string r; uint32_t t0 = millis();
  size_t fimCab = std::string::npos, tam = 0;
  while (millis() - t0 < 5000) {
    uint8_t b[256]; int k = t.read(b, sizeof b);
    if (k < 0) return "";
    r.append((char*)b, k);
    if (fimCab == std::string::npos && (fimCab = r.find("\r\n\r\n")) != std::string::npos) {
      size_t p = r.find("Content-Length: "); tam = atoi(r.c_str() + p + 16);
    }
    if (fimCab != std::string::npos && r.size() >= fimCab + 4 + tam) return r.substr(fimCab + 4, tam);
  }
  return "";
}

static bool corpoCerto(const std::string& c, int n) {
  if ((int)c.size() != n) return false;
  for (int i = 0; i < n; i++) if (c[i] != (char)('a' + i % 26)) return false;
  return true;
}

int main() {
  IPAddress lo(127, 0, 0, 1);
  char e[48];
  printf("P-256 (porta 9441), buffer 4 KB (+325)\n");
  { TlsEnxuto t; t.setBufferSizes(4096, 512);
    bool c = t.connect(lo, 9441, "teste"); t.getLastSSLError(e, sizeof e);
    ok(c, "handshake ECDHE-RSA-AES128-GCM-SHA256 com P-256");
    if (c) {
      ok(corpoCerto(pedir(t, 3431), 3431), "resposta de 16-20 velas (~4,2 KB) cabe em 4 KB");
      ok(corpoCerto(pedir(t, 500), 500), "segundo pedido na mesma conexão (páginas)");
      printf("    maior registro: %u B (o servidor de teste respeita o MFLN pedido)\n", t.maiorRegistro());
      ok(corpoCerto(pedir(t, 6862), 6862), "40 velas chegam (fragmentadas pelo servidor de teste)");
      // registro grande demais (servidor que ignora o MFLN, como a Binance)
      const char* g = "GET /grande HTTP/1.1\r\nHost: teste\r\n\r\n";
      t.write((const uint8_t*)g, strlen(g));
      uint8_t b[64]; int k = 0; uint32_t t0 = millis();
      while (millis() - t0 < 3000 && (k = t.read(b, sizeof b)) == 0) {}
      int cod = t.getLastSSLError(e, sizeof e);
      ok(k < 0 && cod == BR_ERR_TOO_LARGE, "registro de 9000 B recusado com erro 6");
      printf("    erro %d (%s), registro recusado: %u B\n", cod, e, t.registroRecusado());
      ok(t.registroRecusado() == 9000, "tamanho exato do registro recusado");
      ok(!t.connected(), "conexão dada como caída");
      t.stop();
      ok(t.getLastSSLError() == BR_ERR_TOO_LARGE && t.registroRecusado() == 9000, "erro e tamanho continuam depois do stop()");
    } else printf("    erro: %s\n", e);
  }
  printf("P-256 (porta 9442), buffer 8 KB\n");
  { TlsEnxuto t; t.setBufferSizes(8192, 512);
    bool c = t.connect(lo, 9442, "teste");
    ok(c, "handshake com P-256");
    if (c) { ok(corpoCerto(pedir(t, 6862), 6862), "7,6 KB cabe em 8 KB"); ok(corpoCerto(pedir(t, 50), 50), "pedido pequeno depois"); }
    t.stop();
  }
  printf("Cadeia longa de certificados (porta 9444, ~3,7 KB, como a Binance)\n");
  { TlsEnxuto t; t.setBufferSizes(4096, 512);
    bool c = t.connect(lo, 9444, "teste");
    ok(c, "handshake com cadeia de 3 certificados em 4 KB");
    printf("    maior registro do handshake: %u B\n", t.maiorRegistro());
    if (c) ok(corpoCerto(pedir(t, 2000), 2000), "pedido depois da cadeia longa");
    t.stop();
  }
  printf("Cadeia como a do github.com (porta 9445: folha RSA-4096, 3 certificados, ~5 KB; 0.7.2)\n");
  { TlsEnxuto t; t.setBufferSizes(4096, 512);
    bool c = t.connect(lo, 9445, "github.com"); t.getLastSSLError(e, sizeof e);
    ok(c, "handshake com chave RSA-4096 em 4 KB (MFLN)");
    printf("    maior registro do handshake: %u B%s\n", t.maiorRegistro(), c ? "" : e);
    if (c) {
      const char* r = "GET /redir HTTP/1.1\r\nHost: github.com\r\nConnection: keep-alive\r\n\r\n";
      t.write((const uint8_t*)r, strlen(r));
      std::string s; uint32_t t0 = millis();
      while (millis() - t0 < 5000 && s.find("\r\n\r\n") == std::string::npos) {
        uint8_t b[256]; int k = t.read(b, sizeof b); if (k < 0) break; s.append((char*)b, k);
      }
      ok(s.find("Location: https://release-assets") != std::string::npos && s.size() > 5600, "302 com cabeçalho de ~5,8 KB recebido inteiro");
      ok(corpoCerto(pedir(t, 2048), 2048), "pedido seguinte na mesma conexão");
    }
    t.stop();
  }
  printf("Servidor só com AES-CBC (porta 9443)\n");
  { TlsEnxuto t; t.setBufferSizes(4096, 512);
    bool c = t.connect(lo, 9443, "teste"); int cod = t.getLastSSLError(e, sizeof e);
    ok(!c && cod != 0, "recusa sem travar (cifra não oferecida)");
    printf("    erro %d (%s)\n", cod, e);
  }
  printf("Porta fechada\n");
  { TlsEnxuto t; bool c = t.connect(lo, 9449, "teste"); int cod = t.getLastSSLError(e, sizeof e);
    ok(!c && cod == TLS_ERR_TCP, "TCP recusado"); printf("    erro %d (%s)\n", cod, e); }
  printf("Servidor só com X25519 (porta 9446; 0.7.8: o cliente só oferece P-256)\n");
  { TlsEnxuto t; t.setBufferSizes(4096, 512);
    bool c = t.connect(lo, 9446, "teste"); int cod = t.getLastSSLError(e, sizeof e);
    ok(!c && cod != 0, "recusa sem travar (curva não oferecida)");
    printf("    erro %d (%s)\n", cod, e); }
  printf("Reconexões seguidas (vazamento)\n");
  { TlsEnxuto t; t.setBufferSizes(4096, 512); int boas = 0;
    for (int i = 0; i < 40; i++) if (t.connect(lo, 9441, "teste") && corpoCerto(pedir(t, 1000), 1000)) boas++;
    t.stop(); ok(boas == 40, "40 conexões e pedidos seguidos"); }
  if (falhas) { printf("%d FALHA(S)\n", falhas); return 1; }
  printf("todos os testes passaram\n");
  return 0;
}
