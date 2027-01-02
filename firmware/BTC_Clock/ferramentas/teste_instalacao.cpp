// 0.7.4: teste da instalação (instalar e o que ela usa, extraídos do .ino) contra um GitHub simulado:
// 302 com ~5,5 KB de cabeçalho → servidor de arquivos com Range; flash e Updater simulados.
// Uso: py extrair_instalacao.py && g++ -std=c++17 -DTESTE_PC -I.. -I<bearssl>/inc teste_instalacao.cpp ../atualizacao.cpp <bearssl>/build/libbearssl.a
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <strings.h>
#include <stdint.h>
#include <stdlib.h>
#include <string>
#include <vector>
#include <functional>
#include "../atualizacao.h"
#define PSTR(s) (s)
#define PGM_P const char*
#define strcpy_P strcpy
#define snprintf_P snprintf
#define vsnprintf_P vsnprintf
#define strcasecmp_P strcasecmp
#define strncmp_P strncmp
#define strcmp_P strcmp
#define FW_VERSAO "0.7.4"
#define CFG_VERSAO 1
#define PRAZO_REDE_MS 6000
#define ATU_LOC_MAX 1100
#define ATU_SALTOS 5
#define ATU_PEDACO 2048
#define ATU_INST_PRAZO_MS (10UL * 60000UL)
#define ATU_TENTATIVAS 4
#define FLASH_SECTOR_SIZE 4096
#define FS_START_REAL 0x100000u
#define FS_start (0x40200000u + FS_START_REAL)
static uint32_t agoraMs = 0;
static uint32_t millis() { return agoraMs += 1; }
static void delay(uint32_t ms) { agoraMs += ms; }
static void yield() {}
#define registrarD registrar                 // 0.7.9
static void registrar(const char* f, ...) { va_list a; va_start(a, f); printf("    [log] "); vprintf(f, a); printf("\n"); va_end(a); }
static void telaAtu(const char*, const char*) {}
struct Str { std::string s; const char* c_str() const { return s.c_str(); } };
// flash simulada: 1 MB; o Updater grava no fim da área antes do FS
static std::vector<uint8_t> flash(FS_START_REAL, 0xFF);
static int corromperFlashEm = -1;           // byte relido errado (falha de gravação)
static bool trocarModo = false;              // o Updater troca o byte 2 (modo da flash)
struct Esp {
  uint32_t livre = 557056;
  uint32_t getFreeSketchSpace() { return livre; }
  uint32_t getFreeHeap() { return 20000; }
  bool flashRead(uint32_t a, uint32_t* d, size_t n) { if (a + n > flash.size()) return false; memcpy(d, &flash[a], n);
    if (corromperFlashEm >= 0 && (uint32_t)corromperFlashEm >= a && (uint32_t)corromperFlashEm < a + n) ((uint8_t*)d)[corromperFlashEm - a] ^= 0x40; return true; }
} ESP;
struct Upd {
  uint32_t tam = 0, pos = 0, ini = 0; bool fim = false, iniciado = false;
  bool begin(uint32_t t) { tam = t; pos = 0; fim = false; iniciado = true; ini = FS_START_REAL - ((t + 4095) & ~4095u); return t <= ESP.livre; }
  size_t write(const uint8_t* d, size_t n) { if (pos + n > tam) return 0; memcpy(&flash[ini + pos], d, n);
    if (pos == 0 && trocarModo) flash[ini + 2] = 0x03; pos += n; return n; }
  bool end() { fim = pos == tam; return fim; }
  Str getErrorString() { return {"erro simulado"}; }
} Update;
struct Tls {
  static void (*aoEsperar)();
  std::string entrada; size_t pos = 0; bool aberto = false; std::string pedido, host;
  std::function<std::string(const std::string&, const std::string&, const std::string&)> servidor;
  long cortarEm = -1;                        // a conexão cai depois de entregar N bytes (uma vez)
  int read() { if (cortarEm >= 0 && (long)pos >= cortarEm) { aberto = false; cortarEm = -1; entrada.clear(); pos = 0; return -1; }
               return pos < entrada.size() ? (uint8_t)entrada[pos++] : -1; }
  int read(uint8_t* b, size_t n) { size_t k = 0; int c; while (k < n && (c = read()) >= 0) b[k++] = (uint8_t)c; return (int)k; }
  size_t write(const uint8_t* b, size_t n) {
    if (!aberto) return 0;
    pedido.append((const char*)b, n);
    size_t f = pedido.find("\r\n\r\n");
    if (f != std::string::npos) { std::string p = pedido.substr(0, f); pedido.erase(0, f + 4);
      std::string cam = p.substr(4, p.find(" HTTP/1.1") - 4); entrada += servidor(host, cam, p); }
    return n;
  }
  bool connected() { return aberto; }
  int available() { return (int)(entrada.size() - pos); }
  void stop() { aberto = false; entrada.clear(); pos = 0; pedido.clear(); }
  int getLastSSLError(char* e = nullptr, size_t n = 0) const { if (e) snprintf(e, n, "nenhum"); return 0; }
};
void (*Tls::aoEsperar)() = nullptr;
typedef Tls TlsEnxuto;
static Tls tls;
static char trabalho[320], ultimoErro[112] = "erro de TLS simulado", atuErro[80], ghHostB[64];
static bool tlsAtu = false;
static bool atuAlvoEst = true, atuTrocaVar = false;   // 0.8.0: Estável por padrão no teste
static const char GH_HOST[] = "github.com";
static uint32_t ipHost[12]; static uint8_t nivelHost[12];
static std::string ipsBons; static void guardarIp();   // servidores cuja resposta confirmou o IP
static uint8_t indiceHost(const char*) { return 0; }
static int conexoes = 0, falharAbertura = 0;
static void guardarIp() { if (ipsBons.find(tls.host) == std::string::npos) ipsBons += std::string(tls.host) + " "; }
static bool abrirTls(const char* host, uint16_t) { tls.stop(); if (falharAbertura > 0) { falharAbertura--; return false; }
  tls.aberto = true; tls.host = host; conexoes++; return true; }
static Manifesto atuM;
static bool obterOk = true;
static Manifesto manifestoDoTeste;
static bool atuObterManifesto(char*, Manifesto& m) { if (!obterOk) { snprintf(atuErro, sizeof atuErro, "manifesto simulado falhou"); return false; } m = manifestoDoTeste; return true; }
#include "_instalacao.h"

static int falhas = 0;
static void ok(bool c, const char* m) { printf("  %-68s %s\n", m, c ? "ok" : "FALHOU"); if (!c) falhas++; }
static std::vector<uint8_t> bin;
static const std::string ASSET = "https://release-assets.githubusercontent.com/github-production-release-asset/1/2?sp=r&jwt=" + std::string(820, 'J');
static std::string cab302(const std::string& loc) {
  return "HTTP/1.1 302 Found\r\nContent-Security-Policy: " + std::string(3500, 'c') + "\r\nLocation: " + loc +
         "\r\nX-Request-Id: " + std::string(900, 'z') + "\r\nContent-Length: 0\r\n\r\n"; }
static bool saltoInterno = false;             // 0.8.6: 302 com corpo para outro caminho do mesmo servidor
static int pedidosAsset = 0, vencerApos = -1, ignorarRange = 0, rangeErrado = 0, corromperDado = -1;
static std::string servidorPadrao(const std::string& h, const std::string& cam, const std::string& req) {
  if (h == "github.com" && saltoInterno && cam != "/outro")
    return "HTTP/1.1 302 Found\r\nLocation: /outro\r\nContent-Length: 1500\r\n\r\n" + std::string(1500, 'x');
  if (h == "github.com") return cab302(ASSET);
  if (cam != ASSET.substr(ASSET.find("/github-production"))) return "HTTP/1.1 404 X\r\nContent-Length: 0\r\n\r\n";
  pedidosAsset++;
  if (vencerApos >= 0 && pedidosAsset > vencerApos) { vencerApos = -1; return "HTTP/1.1 403 Forbidden\r\nContent-Length: 0\r\n\r\n"; }
  size_t r = req.find("Range: bytes="); long a = atol(req.c_str() + r + 13); long b = atol(req.c_str() + req.find('-', r + 13) + 1);
  if (ignorarRange) return "HTTP/1.1 200 OK\r\nContent-Length: " + std::to_string(bin.size()) + "\r\n\r\n" + std::string(bin.begin(), bin.end());
  if (rangeErrado) a += 1;
  std::string d(bin.begin() + a, bin.begin() + b + 1);
  if (corromperDado >= a && corromperDado <= b) d[corromperDado - a] ^= 1;
  return "HTTP/1.1 206 Partial Content\r\nAccept-Ranges: bytes\r\nContent-Range: bytes " + std::to_string(a) + "-" + std::to_string(b) + "/" +
         std::to_string(bin.size()) + "\r\nContent-Length: " + std::to_string(d.size()) + "\r\n\r\n" + d;
}
static bool rodar(const char* nome, bool esperado) {
  tls.stop(); tls.servidor = servidorPadrao; conexoes = 0; pedidosAsset = 0; atuErro[0] = 0; Update = Upd();
  bool r = instalar();
  char m[100]; snprintf(m, sizeof m, "%s: %s", nome, esperado ? "instala" : "recusa sem liberar a cópia");
  ok(r == esperado && (r ? Update.fim : !Update.fim), m);
  if (!r) printf("    motivo: %s\n", atuErro);
  return r;
}

int main() {
  srand(3);
  bin.resize(502960); for (auto& b : bin) b = (uint8_t)rand(); bin[0] = 0xE9; bin[2] = 0x02;
  strcpy(manifestoDoTeste.versao, "0.7.5"); manifestoDoTeste.tamanho = bin.size(); manifestoDoTeste.config = 1;
  strcpy(manifestoDoTeste.arquivo, "BTC_Clock_0.7.5.bin");
  br_sha256_context h; br_sha256_init(&h); br_sha256_update(&h, bin.data(), bin.size()); br_sha256_out(&h, manifestoDoTeste.sha256);
  printf("Caminho normal\n");
  rodar("502.960 B em pedaços de 2 KB", true);
  ok(pedidosAsset == 246 && conexoes == 2, "246 pedidos ao servidor de arquivos, 2 conexões (github.com + arquivos)");
  printf("    (%d pedidos, %d conexões)\n", pedidosAsset, conexoes);
  saltoInterno = true; rodar("302 com corpo de 1.500 B no mesmo servidor", true);
  ok(conexoes == 2, "o corpo foi lido inteiro: a conexão serviu ao pedido seguinte"); saltoInterno = false;
  trocarModo = true; rodar("Updater troca o byte do modo da flash", true); trocarModo = false;
  printf("Retomada\n");
  vencerApos = 100; rodar("link vence no pedaço 101 (403): pede de novo ao github.com", true);
  tls.cortarEm = 300000; rodar("conexão cai no meio de um pedaço", true);
  falharAbertura = 2; rodar("2 falhas de conexão seguidas", true);
  printf("Recusas (o firmware atual continua)\n");
  falharAbertura = 9; rodar("sem conexão", false); falharAbertura = 0;
  ignorarRange = 1; rodar("servidor sem Range (200 com o arquivo inteiro)", false); ignorarRange = 0;
  rangeErrado = 1; rodar("pedaço diferente do pedido", false); rangeErrado = 0;
  corromperDado = 300001; rodar("um byte trocado no download", false); corromperDado = -1;
  corromperFlashEm = (int)(FS_START_REAL - ((bin.size() + 4095) & ~4095u)) + 123457; rodar("flash relida diferente (gravação ruim)", false); corromperFlashEm = -1;
  { Manifesto s = manifestoDoTeste; strcpy(manifestoDoTeste.versao, "0.7.4"); rodar("versão publicada igual à instalada", false);
    strcpy(manifestoDoTeste.versao, "0.7.3"); rodar("versão publicada mais velha", false); manifestoDoTeste = s; }
  // 0.8.0: variante (Estável: arquivo sem sufixo; Desenvolvimento: _dev.bin)
  { Manifesto s = manifestoDoTeste; strcpy(manifestoDoTeste.arquivo, "BTC_Clock_0.7.5_dev.bin");
    rodar("manifesto de Desenvolvimento num pedido da Estável", false);
    atuAlvoEst = false; strcpy(manifestoDoTeste.arquivo, "BTC_Clock_0.7.5.bin");
    rodar("manifesto da Estável num pedido de Desenvolvimento", false);
    strcpy(manifestoDoTeste.arquivo, "BTC_Clock_0.7.5_dev.bin");
    rodar("Desenvolvimento com o próprio arquivo", true); atuAlvoEst = true; manifestoDoTeste = s; }
  { Manifesto s = manifestoDoTeste; strcpy(manifestoDoTeste.versao, "0.7.4"); atuTrocaVar = true;
    rodar("passagem à Estável aceita a mesma versão", true);
    strcpy(manifestoDoTeste.versao, "0.7.3");
    rodar("passagem à Estável recusa versão mais velha", false);
    atuTrocaVar = false; manifestoDoTeste = s; }
  { uint32_t t = ESP.livre; ESP.livre = 400000; rodar("maior que o espaço da OTA", false); ESP.livre = t; }
  { Manifesto s = manifestoDoTeste; manifestoDoTeste.config = 2; rodar("configuração incompatível", false); manifestoDoTeste = s; }
  obterOk = false; rodar("manifesto falhou", false); obterOk = true;
  { uint8_t b0 = bin[0]; bin[0] = 0x1F; br_sha256_init(&h); br_sha256_update(&h, bin.data(), bin.size()); Manifesto s = manifestoDoTeste;
    br_sha256_out(&h, manifestoDoTeste.sha256); rodar("arquivo que não é imagem do ESP8266", false); bin[0] = b0; manifestoDoTeste = s; }
  if (falhas) { printf("%d FALHA(S)\n", falhas); return 1; }
  printf("todos os testes passaram\n");
  return 0;
}
