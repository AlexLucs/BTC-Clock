// 0.7.2: atualização pelo GitHub — leitura e conferência do manifesto, sem Arduino (testável no PC).
//
// manifest.txt (UTF-8, uma chave=valor por linha, '\n', nesta ordem; gerado por ferramentas/assinar.py):
//   produto=BTC Clock | versao=x.y.z | tamanho=N | sha256=<64 hex> | arquivo=... | config=N |
//   publicado=AAAA-MM-DDTHH:MM:SSZ | notas=... | assinatura=<base64 RSA-2048 PKCS#1 v1.5 SHA-256>
// A assinatura cobre os bytes exatos de todas as linhas antes de "assinatura=" (com o '\n' da linha "notas").
#pragma once
#include <stdint.h>
#include <stddef.h>
#ifdef TESTE_PC
#include <bearssl.h>
#else
#include <bearssl/bearssl.h>
#endif

#define ATU_MAX_MANIFESTO 1024
#define ATU_MAX_NOTAS     200

struct Manifesto {
  char     versao[12];
  uint32_t tamanho;
  uint8_t  sha256[32];
  char     arquivo[48];
  uint16_t config;
  char     publicado[24];
  char     notas[ATU_MAX_NOTAS + 1];
};

enum AtuErro : uint8_t { ATU_OK, ATU_FORMATO, ATU_ASSINATURA, ATU_PRODUTO };
const char* atuErroTexto(AtuErro e);

// Confere a assinatura (sig de 256 B) do hash SHA-256 com a chave pública. 1 = válida.
// No aparelho, chamar atuRsaPilha (roda na pilha de 6 KB da BearSSL, como o TLS).
extern "C" int atuRsa(const uint8_t* sig, const uint8_t* hash32, const br_rsa_public_key* pk);
int atuRsaPilha(const uint8_t* sig, const uint8_t* hash32, const br_rsa_public_key* pk);

// Lê e confere o manifesto inteiro (txt com n bytes). ATU_OK só com formato, produto e assinatura certos.
AtuErro manifestoLer(const char* txt, size_t n, const br_rsa_public_key& pk, Manifesto& m);

// Compara versões "x.y.z": -1 (a < b), 0, 1; -2 se alguma não for x.y.z.
int versaoComparar(const char* a, const char* b);

// "https://host/caminho": copia o host (até nh-1) e aponta o caminho (começa em '/'). false = não serve.
bool urlDividir(const char* url, char* host, size_t nh, const char** caminho);
