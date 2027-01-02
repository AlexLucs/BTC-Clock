// Teste do cliente DNS (dns_simples.cpp) no PC: g++ -O2 -I.. teste_dns.cpp ../dns_simples.cpp
// Respostas montadas como as de um servidor real: CNAMEs em cadeia, nomes comprimidos, vários A.
#include "../dns_simples.h"
#include <stdio.h>
#include <string.h>
#include <vector>
#include <string>

static int falhas = 0;
static void ok(bool c, const char* m) { printf("  %-60s %s\n", m, c ? "ok" : "FALHOU"); if (!c) falhas++; }

typedef std::vector<uint8_t> V;
static void nome(V& v, const std::string& s) {
  size_t i = 0;
  while (i < s.size()) { size_t f = s.find('.', i); if (f == std::string::npos) f = s.size();
    v.push_back((uint8_t)(f - i)); for (size_t k = i; k < f; k++) v.push_back(s[k]); i = f + 1; }
  v.push_back(0);
}
static void u16(V& v, unsigned x) { v.push_back(x >> 8); v.push_back(x & 255); }
static void u32(V& v, unsigned x) { u16(v, x >> 16); u16(v, x & 0xFFFF); }

// resposta: pergunta + CNAME (comprimido para a pergunta) + CNAME + 2 registros A
static V resposta(uint16_t id, const char* host, int rcode = 0, bool comA = true) {
  V v; u16(v, id); v.push_back(0x81); v.push_back(0x80 | rcode); u16(v, 1); u16(v, comA ? 4 : 1); u16(v, 0); u16(v, 0);
  nome(v, host); u16(v, 1); u16(v, 1);
  // CNAME: nome = ponteiro para a pergunta (0xC00C), dados = nome completo
  V alvo1; nome(alvo1, "d1abc.cloudfront.net");
  v.push_back(0xC0); v.push_back(0x0C); u16(v, 5); u16(v, 1); u32(v, 60); u16(v, alvo1.size()); v.insert(v.end(), alvo1.begin(), alvo1.end());
  if (!comA) return v;
  size_t pos1 = v.size() - alvo1.size();
  V alvo2; nome(alvo2, "edge.cloudfront.net");
  v.push_back(0xC0 | (pos1 >> 8)); v.push_back(pos1 & 255); u16(v, 5); u16(v, 1); u32(v, 60); u16(v, alvo2.size()); v.insert(v.end(), alvo2.begin(), alvo2.end());
  size_t pos2 = v.size() - alvo2.size();
  for (int k = 0; k < 2; k++) { v.push_back(0xC0 | (pos2 >> 8)); v.push_back(pos2 & 255); u16(v, 1); u16(v, 1); u32(v, 37); u16(v, 4);
    v.push_back(108); v.push_back(139); v.push_back(137); v.push_back(44 + k); }
  return v;
}

int main() {
  uint8_t b[300];
  printf("Consulta\n");
  size_t n = dnsMontarConsulta(b, sizeof b, 0xBEEF, "data-stream.binance.vision");
  V esp; u16(esp, 0xBEEF); u16(esp, 0x0100); u16(esp, 1); u16(esp, 0); u16(esp, 0); u16(esp, 0); nome(esp, "data-stream.binance.vision"); u16(esp, 1); u16(esp, 1);
  ok(n == esp.size() && !memcmp(b, esp.data(), n), "bytes iguais aos de uma consulta A padrão");
  ok(dnsMontarConsulta(b, sizeof b, 1, "") == 0, "nome vazio recusado");
  ok(dnsMontarConsulta(b, sizeof b, 1, "a..b") == 0, "rótulo vazio recusado");
  std::string longo(64, 'x'); longo += ".com";
  ok(dnsMontarConsulta(b, sizeof b, 1, longo.c_str()) == 0, "rótulo de 64 caracteres recusado");
  ok(dnsMontarConsulta(b, 20, 1, "api.binance.com") == 0, "buffer pequeno recusado");

  printf("Resposta\n");
  uint8_t ip[4]; uint32_t ttl = 0;
  V r = resposta(0x1234, "api.binance.com");
  ok(dnsLerResposta(r.data(), r.size(), 0x1234, ip, &ttl) && ip[0] == 108 && ip[3] == 44 && ttl == 37,
     "CNAME em cadeia + nomes comprimidos: 1º registro A");
  ok(!dnsLerResposta(r.data(), r.size(), 0x1235, ip, &ttl), "id diferente recusado");
  V nx = resposta(0x1234, "nao.existe", 3, false);
  ok(!dnsLerResposta(nx.data(), nx.size(), 0x1234, ip, &ttl), "código 3 (nome não existe) recusado");
  V so = resposta(0x1234, "api.binance.com", 0, false);
  ok(!dnsLerResposta(so.data(), so.size(), 0x1234, ip, &ttl), "só CNAME, sem registro A: falha");
  bool algum = false;
  for (size_t corte = 0; corte < r.size(); corte++) algum |= dnsLerResposta(r.data(), corte, 0x1234, ip, &ttl) && corte < r.size() - 4 * 16 + 4;
  ok(!algum, "resposta cortada em qualquer ponto não lê além do fim");
  V laco = r; laco[12 + 17] = 0xC0; laco[12 + 18] = 12;   // ponteiro que aponta para si mesmo (dentro da pergunta)
  dnsLerResposta(laco.data(), laco.size(), 0x1234, ip, &ttl);
  ok(true, "ponteiro em laço não trava");
  // 0.0.0.0 como primeiro A (bloqueio)
  V bl = r; size_t a1 = r.size() - 16 - 4; bl[a1] = 0; bl[a1 + 1] = 0; bl[a1 + 2] = 0; bl[a1 + 3] = 0;
  ok(!dnsLerResposta(bl.data(), bl.size(), 0x1234, ip, &ttl), "0.0.0.0 (bloqueio) recusado");
  const uint8_t locais[][4] = {{192,168,101,1},{10,0,0,1},{172,16,0,1},{172,31,255,1},{127,0,0,1},{169,254,1,1},{100,64,0,1},{100,127,9,9},{224,0,0,1},{255,255,255,255},{0,1,2,3}};
  const uint8_t publicos[][4] = {{57,180,91,80},{108,138,7,44},{172,15,0,1},{172,32,0,1},{192,167,1,1},{192,169,1,1},{100,63,0,1},{100,128,0,1},{169,253,1,1},{11,0,0,1},{223,1,1,1},{140,82,112,3}};
  bool certo = true;
  for (auto& x : locais) certo &= dnsIpLocal(x);
  for (auto& x : publicos) certo &= !dnsIpLocal(x);
  ok(certo, "IP da rede local reconhecido; os vizinhos públicos, não");
  // tudo aleatório: nunca trava nem lê fora
  unsigned s = 1;
  for (int i = 0; i < 200000; i++) { uint8_t x[64]; for (auto& c : x) { s = s * 1103515245 + 12345; c = s >> 16; }
    x[0] = 0x12; x[1] = 0x34; dnsLerResposta(x, sizeof x, 0x1234, ip, &ttl); }
  ok(true, "200 mil respostas aleatórias sem travar");
  if (falhas) { printf("%d FALHA(S)\n", falhas); return 1; }
  printf("todos os testes passaram\n");
  return 0;
}
