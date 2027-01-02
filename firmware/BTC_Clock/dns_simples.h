// Cliente DNS mínimo (0.5.2): monta a consulta A e lê a resposta, sem Arduino (testado no PC:
// ferramentas/teste_dns.cpp). O envio por UDP fica no .ino.
//
// Por que não o DNS do lwIP: ele espera ~6 s (tentativas de 1, 2 e 3 s) antes de desistir de um
// servidor, e o servidor é global. No relógio do Leon a 1ª consulta aos nomes *.binance.vision pelo
// DNS do roteador demorava ~6 s e falhava, travando cada reconexão. Aqui o firmware escolhe o servidor
// (9.9.9.9 primeiro, o do roteador se ele falhar) e o prazo de cada um.
#pragma once
#include <stdint.h>
#include <stddef.h>

// Consulta tipo A, classe IN, com recursão. Devolve o tamanho (0 se o nome for inválido ou não couber).
size_t dnsMontarConsulta(uint8_t* b, size_t cap, uint16_t id, const char* host);

// Lê a resposta: confere id, resposta (QR), código 0 e devolve o primeiro registro A (segue CNAMEs,
// que vêm antes na seção de respostas). Nomes comprimidos aceitos. false se não houver A válido.
bool dnsLerResposta(const uint8_t* b, size_t n, uint16_t id, uint8_t ip[4], uint32_t* ttl);

// IP que nenhum servidor da internet usa (rede local, do provedor, do próprio aparelho, multicast): é o que um
// roteador sem internet devolve para levar o navegador à página dele.
bool dnsIpLocal(const uint8_t ip[4]);
