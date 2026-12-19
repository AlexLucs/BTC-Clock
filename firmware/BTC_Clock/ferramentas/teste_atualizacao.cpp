// 0.7.2: teste do atualizacao.cpp no PC (manifesto, assinatura, versões, URL). Uso: ferramentas/teste_atualizacao.sh
#include "../atualizacao.h"
#include "chave_publica.h"          // chave de TESTE (gerada pelo .sh numa pasta temporária)
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <string>

static int falhas = 0;
static void ok(bool c, const char* m) { printf("  %-64s %s\n", m, c ? "ok" : "FALHOU"); if (!c) falhas++; }
static std::string ler(const char* f) { FILE* a = fopen(f, "rb"); std::string s; if (!a) return s; char b[4096]; size_t k; while ((k = fread(b, 1, sizeof b, a))) s.append(b, k); fclose(a); return s; }

int main(int argc, char** argv) {
  br_rsa_public_key pk = {(unsigned char*)CHAVE_PUB_N, sizeof CHAVE_PUB_N, (unsigned char*)CHAVE_PUB_E, sizeof CHAVE_PUB_E};
  std::string bom = ler(argv[1]), outra = ler(argv[2]);
  Manifesto m;
  printf("Manifesto\n");
  ok(manifestoLer(bom.data(), bom.size(), pk, m) == ATU_OK, "manifesto assinado pelo assinar.py: válido");
  ok(!strcmp(m.versao, "0.7.3") && m.tamanho == 490000 && m.config == 1, "versão, tamanho e config lidos");
  ok(!strcmp(m.arquivo, "BTC_Clock_0.7.3.bin") && !strcmp(m.notas, "Notas: ação e acentuação"), "arquivo e notas (UTF-8) lidos");
  ok(m.sha256[0] != 0 || m.sha256[1] != 0, "sha256 lido");
  ok(manifestoLer(outra.data(), outra.size(), pk, m) == ATU_ASSINATURA, "assinado com outra chave: recusado");
  { std::string s = bom; size_t p = s.find("versao=0.7.3"); s[p + 11] = '4'; ok(manifestoLer(s.data(), s.size(), pk, m) == ATU_ASSINATURA, "versão trocada (0.7.4): assinatura inválida"); }
  { std::string s = bom; size_t p = s.find("sha256=") + 7; s[p] = s[p] == 'a' ? 'b' : 'a'; ok(manifestoLer(s.data(), s.size(), pk, m) == ATU_ASSINATURA, "hash do .bin trocado: assinatura inválida"); }
  { std::string s = bom; size_t p = s.find("assinatura=") + 20; s[p] = s[p] == 'A' ? 'B' : 'A'; ok(manifestoLer(s.data(), s.size(), pk, m) == ATU_ASSINATURA, "assinatura alterada: inválida"); }
  { std::string s = bom.substr(0, bom.size() - 1); ok(manifestoLer(s.data(), s.size(), pk, m) == ATU_FORMATO, "sem o \\n final: mal formado"); }
  { std::string s = bom; size_t p = s.find("tamanho="); s.insert(p, "x=1\n"); ok(manifestoLer(s.data(), s.size(), pk, m) == ATU_FORMATO, "campo a mais no meio: mal formado"); }
  { std::string s = bom; size_t p = s.find("\n"); s.replace(0, p, "produto=Outro"); ok(manifestoLer(s.data(), s.size(), pk, m) == ATU_PRODUTO, "outro produto: recusado"); }
  { std::string s = bom; size_t p = s.find("\n"); s.insert(p, "\r"); ok(manifestoLer(s.data(), s.size(), pk, m) != ATU_OK, "CRLF: recusado"); }
  { std::string s(2000, 'a'); s += "\n"; ok(manifestoLer(s.data(), s.size(), pk, m) == ATU_FORMATO, "maior que 1 KB: recusado"); }
  // 0.8.6: base64 com sobras de bits no último caractere (mesmos bytes, texto diferente): recusado
  { std::string s = bom; size_t p = s.find_last_not_of("=\n"); bool algum = false;
    for (char c : std::string("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/")) {
      if (c == bom[p]) continue; s[p] = c; if (manifestoLer(s.data(), s.size(), pk, m) == ATU_OK) algum = true; }
    ok(!algum, "assinatura com o último caractere trocado: sempre recusada"); }
  // mutações aleatórias: nunca aceitar, nunca estourar (rodar também com ASan/UBSan)
  srand(7); int aceitos = 0;
  for (int i = 0; i < 20000; i++) {
    std::string s = bom; int k = 1 + rand() % 3;
    for (int j = 0; j < k; j++) { size_t p = rand() % s.size(); int op = rand() % 3;
      if (op == 0) s[p] = (char)(rand() % 256); else if (op == 1) s.erase(p, 1); else s.insert(p, 1, (char)(rand() % 256)); }
    if (s != bom && manifestoLer(s.data(), s.size(), pk, m) == ATU_OK) aceitos++;
  }
  ok(aceitos == 0, "20 mil mutações aleatórias: nenhuma aceita");
  printf("Versões\n");
  ok(versaoComparar("0.7.2", "0.7.1") == 1 && versaoComparar("0.7.1", "0.7.2") == -1 && versaoComparar("0.7.2", "0.7.2") == 0, "0.7.2 > 0.7.1, igual = 0");
  ok(versaoComparar("0.10.0", "0.9.9") == 1 && versaoComparar("1.0.0", "0.99.99") == 1, "0.10.0 > 0.9.9 (numérico, não texto)");
  ok(versaoComparar("0.7", "0.7.1") == -2 && versaoComparar("0.7.1a", "0.7.1") == -2 && versaoComparar("0.7.1000", "0.7.1") == -2, "formatos inválidos: -2");
  printf("URL\n");
  char h[64]; const char* c;
  ok(urlDividir("https://release-assets.githubusercontent.com/a/b?x=1&y=2", h, sizeof h, &c) && !strcmp(h, "release-assets.githubusercontent.com") && !strcmp(c, "/a/b?x=1&y=2"), "host e caminho");
  ok(!urlDividir("http://github.com/x", h, sizeof h, &c), "http recusado (só https)");
  ok(!urlDividir("https://github.com:8443/x", h, sizeof h, &c) && !urlDividir("https://u@github.com/x", h, sizeof h, &c), "porta e usuário recusados");
  ok(!urlDividir("https://github.com", h, sizeof h, &c), "sem caminho recusado");
  { std::string l = "https://" + std::string(70, 'a') + ".com/x"; ok(!urlDividir(l.c_str(), h, sizeof h, &c), "host longo demais recusado"); }
  if (falhas) { printf("%d FALHA(S)\n", falhas); return 1; }
  printf("todos os testes passaram\n");
  return 0;
}
