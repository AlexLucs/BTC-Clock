// 0.7.2: teste da busca do manifesto (atuBuscar e o cabeçalho em fluxo) contra um GitHub simulado com as
// respostas medidas em 01/12 (302 com ~5,8 KB de cabeçalho, Location de ~940 B, 3 saltos).
// Uso: py extrair_verificacao.py && g++ -std=c++17 -I.. teste_verificacao.cpp ../atualizacao.cpp <bearssl> && ./a.out
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <strings.h>
#include <stdint.h>
#include <stdlib.h>
#include <string>
#include <map>
#include <vector>
#include <functional>
#include "../atualizacao.h"
#define PSTR(s) (s)
#define PGM_P const char*
#define strcpy_P strcpy
#define strcat_P strcat
#define snprintf_P snprintf
#define vsnprintf_P vsnprintf
#define strcasecmp_P strcasecmp
#define strncmp_P strncmp
#define FW_VERSAO "0.7.2"
#define PRAZO_REDE_MS 6000
#define ATU_LOC_MAX 1100
#define ATU_SALTOS 5
static uint32_t agoraMs = 0;
static uint32_t millis() { return agoraMs += 1; }
static void delay(int) {}
struct Tls {
  static void (*aoEsperar)();
  std::string entrada; size_t pos = 0; bool aberto = false; std::string pedido;
  std::function<std::string(const std::string&, const std::string&)> servidor;
  std::string host; int fecharApos = -1;   // corta a conexão depois de N bytes (queda no meio)
  int read() { if (fecharApos >= 0 && (int)pos >= fecharApos) { aberto = false; return -1; }
               return pos < entrada.size() ? (uint8_t)entrada[pos++] : -1; }
  int read(uint8_t* b, size_t n) { size_t k = 0; int c; while (k < n && (c = read()) >= 0) b[k++] = (uint8_t)c; return (int)k; }
  size_t write(const uint8_t* b, size_t n) {
    if (!aberto) return 0;
    pedido.append((const char*)b, n);
    size_t f = pedido.find("\r\n\r\n");
    if (f != std::string::npos) { std::string p = pedido.substr(0, f); pedido.erase(0, f + 4);
      std::string cam = p.substr(4, p.find(" HTTP/1.1") - 4); entrada += servidor(host, cam); }
    return n;
  }
  bool connected() { return aberto && !(fecharApos >= 0 && (int)pos >= fecharApos); }
  int available() { return (int)(entrada.size() - pos); }
  void stop() { aberto = false; entrada.clear(); pos = 0; pedido.clear(); }
  int getLastSSLError(char* e = nullptr, size_t n = 0) const { if (e) snprintf(e, n, "nenhum"); return 0; }
};
void (*Tls::aoEsperar)() = nullptr;
typedef Tls TlsEnxuto;
static Tls tls;
static char trabalho[320], ultimoErro[112], atuErro[80], ghHostB[64];
static const char GH_HOST[] = "github.com";
// 0.8.0: no firmware são prefixos; canal e manifesto vêm da variante (Estável: latest/manifest.txt; Desenvolvimento: teste/manifest_dev.txt)
static const char GH_ESTAVEL_P[] = "/AlexLucs/BTC-Clock/releases/latest/download/";
static const char GH_TESTE_P[] = "/AlexLucs/BTC-Clock/releases/download/teste/";
#define GH_ESTAVEL GH_ESTAVEL_P
#define GH_TESTE GH_TESTE_P
static const std::string EST = std::string(GH_ESTAVEL_P) + "manifest.txt";
static bool atuAlvoEst = true;
static uint32_t ipHost[12]; static uint8_t nivelHost[12];
static std::string ipsBons; static void guardarIp();   // servidores cuja resposta confirmou o IP
static uint8_t indiceHost(const char*) { return 0; }
static std::map<std::string, int> conexoes;
static void guardarIp() { if (ipsBons.find(tls.host) == std::string::npos) ipsBons += std::string(tls.host) + " "; }
static bool abrirTls(const char* host, uint16_t) { tls.stop(); tls.aberto = true; tls.host = host; conexoes[host]++; return true; }
#include "_verificacao.h"

static int falhas = 0;
static void ok(bool c, const char* m) { printf("  %-66s %s\n", m, c ? "ok" : "FALHOU"); if (!c) falhas++; }
static std::string cabGrande(int cod, const std::string& loc, bool fechar = false, const char* extra = "") {
  std::string r = "HTTP/1.1 " + std::to_string(cod) + (cod == 302 ? " Found" : " X") + "\r\nServer: github.com\r\nContent-Type: text/html; charset=utf-8\r\n";
  r += "Content-Security-Policy: " + std::string(3500, 'c') + "\r\n";
  if (!loc.empty()) r += "Location: " + loc + "\r\n";
  r += "X-GitHub-Request-Id: " + std::string(900, 'z') + "\r\n" + extra;
  r += std::string("Content-Length: 0\r\n") + (fechar ? "Connection: close\r\n" : "") + "\r\n";
  return r;
}
static const std::string MAN = "produto=BTC Clock\nversao=0.7.3\n...manifesto de teste...\n";
static std::string ok200(const std::string& corpo, const char* extra = "") {
  return "HTTP/1.1 200 OK\r\nContent-Type: application/octet-stream\r\nAccept-Ranges: bytes\r\n" + std::string(extra) +
         "Content-Length: " + std::to_string(corpo.size()) + "\r\n\r\n" + corpo;
}
static const std::string ASSET = "https://release-assets.githubusercontent.com/github-production-release-asset/1/2?sp=r&sv=2018&jwt=" + std::string(820, 'J');

static bool rodar(std::function<std::string(const std::string&, const std::string&)> srv, std::string& corpo) {
  conexoes.clear(); tls.stop(); tls.servidor = srv; tls.fecharApos = -1; atuErro[0] = 0;
  static char buf[ATU_LOC_MAX + ATU_MAX_MANIFESTO]; size_t n = 0;
  bool r = atuBuscar(buf, buf + ATU_LOC_MAX, n);
  corpo.assign(buf + ATU_LOC_MAX, r ? n : 0);
  return r;
}

int main() {
  std::string c;
  printf("Cadeia real: latest -> tag -> servidor de arquivos\n");
  { bool r = rodar([](const std::string& h, const std::string& cam) -> std::string {
      if (h == "github.com" && cam == EST) return cabGrande(302, "https://github.com/AlexLucs/BTC-Clock/releases/download/v0.7.3/manifest.txt");
      if (h == "github.com" && cam == "/AlexLucs/BTC-Clock/releases/download/v0.7.3/manifest.txt") return cabGrande(302, ASSET);
      if (h == "release-assets.githubusercontent.com" && cam == ASSET.substr(ASSET.find("/github-production"))) return ok200(MAN);
      return "HTTP/1.1 500 X\r\nContent-Length: 0\r\n\r\n"; }, c);
    ok(r && c == MAN, "manifesto recebido inteiro");
    ok(conexoes["github.com"] == 1, "os 2 saltos no github.com na mesma conexão (keep-alive)");
    ok(conexoes["release-assets.githubusercontent.com"] == 1 && !strcmp(ghHostB, "release-assets.githubusercontent.com"), "1 conexão ao servidor de arquivos");
    printf("    (Location de %zu B; cabeçalho de %zu B)\n", ASSET.size(), cabGrande(302, ASSET).size()); }
  printf("Desenvolvimento (0.8.0)\n");
  { atuAlvoEst = false; std::string pedido;
    bool r = rodar([&](const std::string& h, const std::string& cam) -> std::string { pedido = cam; return ok200(MAN); }, c);
    atuAlvoEst = true; ok(r && pedido == std::string(GH_TESTE_P) + "manifest_dev.txt", "Desenvolvimento pede releases/download/teste/manifest_dev.txt"); }
  printf("Erros\n");
  { bool r = rodar([](const std::string&, const std::string&) -> std::string { return cabGrande(404, ""); }, c);
    ok(!r && strstr(atuErro, "nenhuma versão publicada"), "404: nenhuma versão publicada"); printf("    %s\n", atuErro); }
  { bool r = rodar([](const std::string&, const std::string&) -> std::string { return cabGrande(302, "https://x.com/" + std::string(1200, 'a')); }, c);
    ok(!r && strstr(atuErro, "Location maior"), "Location maior que 1100 B: recusado"); }
  { bool r = rodar([](const std::string&, const std::string& cam) -> std::string { return cabGrande(302, cam); }, c);
    ok(!r && strstr(atuErro, "redirecionamentos demais"), "laço de redirecionamentos: para em 5"); }
  { bool r = rodar([](const std::string&, const std::string&) -> std::string { return ok200(std::string(2000, 'm')); }, c);
    ok(!r && strstr(atuErro, "tamanho inválido"), "manifesto de 2 KB: recusado"); }
  { bool r = rodar([](const std::string&, const std::string&) -> std::string {
      return "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n5\r\nabcde\r\n0\r\n\r\n"; }, c);
    ok(!r && strstr(atuErro, "tamanho inválido"), "resposta chunked: recusada"); }
  { ipsBons.clear(); rodar([](const std::string&, const std::string&) -> std::string { return cabGrande(307, "http://192.168.101.1/html/redirect.html"); }, c);
    ok(ipsBons.empty(), "página do roteador no lugar do GitHub: o IP não fica como reserva"); }
  { bool r = rodar([](const std::string&, const std::string&) -> std::string { return cabGrande(302, "http://github.com/x"); }, c);
    ok(!r && strstr(atuErro, "Location inválido"), "Location em http (sem TLS): recusado"); }
  { bool r = rodar([](const std::string&, const std::string&) -> std::string { return cabGrande(302, ""); }, c);
    ok(!r && strstr(atuErro, "sem Location"), "302 sem Location: recusado"); }
  printf("Variações do servidor\n");
  { bool r = rodar([](const std::string& h, const std::string& cam) -> std::string {
      if (cam == EST) return cabGrande(302, "/AlexLucs/BTC-Clock/releases/download/v0.7.3/manifest.txt", true);
      return ok200(MAN); }, c);
    ok(r && c == MAN && conexoes["github.com"] == 2, "Location relativo com Connection: close: reconecta"); }
  { bool r = rodar([](const std::string& h, const std::string& cam) -> std::string {
      if (cam == EST) return "HTTP/1.1 302 Found\nLocation: " + ASSET + "\nContent-Length: 0\n\n";   // sem \r
      return ok200(MAN); }, c);
    ok(r && c == MAN, "linhas só com \\n (sem \\r)"); }
  { bool r = rodar([](const std::string&, const std::string&) -> std::string { return ok200(MAN, "X-Linha-Sem-Dois-Pontos\r\n"); }, c);
    ok(r && c == MAN, "linha de cabeçalho estranha é ignorada"); }
  printf("Queda no meio (cada ponto do 1º cabeçalho e do manifesto)\n");
  { std::string resp = cabGrande(302, ASSET); int ruins = 0, n = 0;
    for (int corte = 0; corte < (int)resp.size(); corte += 37, n++) {
      conexoes.clear(); tls.stop(); atuErro[0] = 0;
      tls.servidor = [&](const std::string&, const std::string&) { return resp; };
      static char buf[ATU_LOC_MAX + ATU_MAX_MANIFESTO]; size_t k = 0;
      tls.fecharApos = corte;
      bool r = atuBuscar(buf, buf + ATU_LOC_MAX, k);
      if (r) ruins++;
    }
    tls.fecharApos = -1;
    char m[80]; snprintf(m, sizeof m, "%d cortes no cabeçalho: todos dão erro, nenhum trava", n); ok(ruins == 0, m); }
  if (falhas) { printf("%d FALHA(S)\n", falhas); return 1; }
  printf("todos os testes passaram\n");
  return 0;
}
