// BTC Clock — firmware próprio do Smart Weather Clock (SD / SD Pro)
// Fase 4: configuração salva (telas, período, brilho, modo, senha, Wi-Fi, proteção de tela).
// Fase 3: telas Principal (igual ao btc_tela.py) e Gráfico (velas), em rodízio.
// Cotação só por conexão contínua (WebSocket combinado da Binance: um miniTicker por par), como no
// BTC Status; por REST, só o histórico das velas, a abertura do dia e a cotação inicial.
// Tabela de inicialização da tela do firmware original.
// 0.7.2: verificação de versão nova pelo GitHub (manifesto assinado, RSA-2048; ver atualizacao.h), uma vez
// por semana (0.8.3; antes a cada 24 h) na passada da proteção de tela ("Procurando atualizações" piscando) ou num momento sorteado
// com a proteção desligada, e pelo botão "Verificar agora"; aviso no topo da página; canal estável ou de
// teste. Passada da proteção com 10 s fixos. Modo seguro: 3 travamentos seguidos antes de 60 s → a próxima
// partida sobe só com Wi-Fi, a página mínima e a /update. A instalação pelo GitHub entra na 0.7.4.
// 0.7.3: sonda após 15 s sem confirmação (pings não contam), queda se ela não responder em 10 s ou sem
// nenhum quadro por 25 s; textos de ajuda da página em uma linha.
// 0.7.4: instalação pelo GitHub ("Instalar agora" na página): reinicia em modo atualização (só tela, Wi-Fi e
// TLS), confere de novo o manifesto assinado, baixa o .bin em pedaços de 2 KB por Range (cabem no buffer
// TLS de 4 KB), confere o SHA-256 do que chegou e o da flash relida, e só então libera a cópia pelo eboot.
// Qualquer falha antes disso: reinício no firmware atual, intacto. Resultado na memória RTC.
// 0.7.5: atualização automática (opção): versão nova detectada é instalada entre 02:00 e 05:00, no máximo
// uma tentativa automática por dia. Resposta da página que passa de 2 s (navegador que não lê) é cortada:
// até a 0.7.4 cada parte esperava até 5 s, e um GET /api/log parou o loop 21 s (01/12 19:21).
// 0.7.8: página: escolha de telas não volta mais por um status antigo (seq + pendente); gráficos comparados como
//  conjunto. Tamanho (−25 KB): faces intermediárias do preço e da variação derivadas da maior (tela.cpp reduz
//  por média de área), driver próprio da tela (lcd.h, sem TFT_eSPI), TLS só com P-256, statusHttp no lugar do
//  sscanf, sem Serial.
// 0.7.9: variante sem o Diagnóstico (estatísticas, medições, seções do status e da página), log só de eventos
//  (anel de 384 B), heap com os padrões do core. Credenciais de reserva do Wi-Fi lidas na hora (−196 B de RAM).
// 0.8.2: "Última instalação" também para o firmware gravado pela página (/update); só no Desenvolvimento.
// 0.8.3: verificação de atualizações uma vez por semana; hora da última verificação e versão publicada
//  encontrada guardadas na configuração salva (antiga reserva), para valerem depois de faltar energia.
// 0.8.4: só a página: lista dos pares da Binance numa janela (buscada pelo navegador) no lugar do link; resposta
//  visual ao toque, botões bloqueados até o relógio responder e comando repetido ignorado.
// 0.8.7: o resultado da troca de rede aparece no topo da página; salvar sem mudança vai ao log.
// 0.8.6: revisão geral. Rotas que mudam algo só por POST (o navegador não manda Sec-Fetch-Site em http://: os GET
//  aceitavam pedidos de outros sites); página não abre dentro de outra. Vigia e histórico sem o estouro de
//  24,8 dias. OTA que falha na escrita não trava a seguinte. Salvar sem mudança não grava a flash. Página: aviso
//  de relógio sem contato, janelas fecham com Esc ou clique fora.
// 0.8.5: só as páginas: com uma janela aberta a página de baixo não rola; borda inteira na opção marcada;
//  "Update" da /update bloqueado durante a conferência e o envio.
// 0.8.1: página: lista de pares do menu editável e recentes (localStorage do navegador), link para os pares da
// Binance; a Estável não mostra a variante nem a última instalação.
// 0.8.0: variantes e canais unificados: Estável (-DESTAVEL=1, release "latest", manifest.txt, BTC_Clock_x.bin) e
//  Desenvolvimento (release "teste", manifest_dev.txt, BTC_Clock_x_dev.bin); sem seletor de canal; só o
//  Desenvolvimento oferece a passagem à Estável. Página: o status não sobrescreve mais controles com mudança
//  pendente (comando na fila, envio adiado ou clique depois do pedido).
// 0.7.7: Principal com até 3 pares e gráficos livres (período + par, até 3), rodízio agrupado por par;
// cotação inicial pelo REST; sonda que se ajusta (20 a 60 s); preço com no mínimo 2 casas; abertura do dia
// por par; constantes da RAM para a flash.
// 0.7.6: sonda após 20 s sem confirmação e queda após 30 s de silêncio; DNS escolhido numa lista (Quad9,
// Cloudflare, Google, OpenDNS, AdGuard, NextDNS, DHCP da rede ou outro); a reserva é o DNS do DHCP da rede,
// zerado ao cair ou trocar de rede; motivo da partida após instalar pelo GitHub; até 3 pares da Binance
// (um por tela); fontes em nibbles (-10 KB) e página minificada.
// 0.7.1: senha da tela de acesso em fonte grande (PS28, embaixo de "Senha:"); senha na tela por 1 min.
// 0.7.0: tela de acesso "Acesse <IP> / Usuário: admin / Senha: ..." por 3 min; o mesmo firmware não é
// gravado de novo (página: versão escrita no arquivo; firmware: arquivo idêntico ao atual).
// 0.6.9: senha na tela por 1 min quando a partida anterior foi desligada da tomada antes de 10 s
// (registro de partidas no setor da configuração); nenhuma senha escrita no firmware; senha gerada só
// vale se for salva; "Restaurar padrão" e troca de Wi-Fi informam falha ao salvar; "Restaurar padrão" e
// "Esquecer" esperam o teste de rede; apagar o setor sem alocação depois de apagar; pedidos de outros
// sites recusados (403), com OTA própria no lugar da ESP8266HTTPUpdateServer; voltas acima de 3 s no
// log com a rota da página; "Salvar" pela página registra o IP.
// 0.6.8: o lote termina quando um passo não tem nada a buscar (período tirado antes de ser buscado ou
// um novo que só copia de outro); antes ficava preso e o WebSocket não abria.
// 0.6.6: o lote do histórico anda um passo por volta do loop (um gráfico ou a abertura do dia, com a
// conexão aberta entre eles) e o WebSocket abre na volta seguinte: sem ~6 s seguidos de loop parado;
// "maior silêncio" não conta as reconexões pedidas pelo firmware; tela do gráfico sem MÁX/MÍN e com o
// período em 16 px ("6 H · 15 MIN"); página com os períodos em botões e a prévia da sequência.
// 0.6.5: até 3 gráficos em rodízio (sempre do menor período para o maior), com a Principal entre eles
// ou não; vela em curso pelo preço do miniTicker (o stream não assina mais velas: ~35–40% menos
// mensagens); histórico dos gráficos num lote só (um pedido por intervalo da Binance); variação no dia
// (desde 00:00 de Brasília) na Principal, como opção; Diagnóstico com P50 e hora da fragmentação
// máxima, a volta do loop mais longa com hora e contexto, o último lote do histórico e a abertura do dia.
// 0.6.3: servidor preferido que falhou volta de verdade a cada 30 min (a conexão estável na reserva é
// fechada para testá-lo; se ele falhar, volta na hora à reserva) e pode ser escolhido de novo na página
// para voltar já; os menus de servidores mostram o que está em uso e quando o preferido é tentado.
// 0.5.2: DNS próprio (dns_simples.cpp): 9.9.9.9 (Quad9) com prazo curto, o DNS do roteador se ele
// falhar e o último IP que funcionou como reserva; 9.9.9.9 também é o 1º DNS do sistema (NTP).
// Diagnóstico revisto: unidades no valor (KB, B, ms/s), ordem agora/último · P50 · extremos, linhas
// redundantes juntas, handshake separado por WebSocket e histórico, seção DNS, NTP com a última hora.
// 0.5.1: histórico pelo api.binance.com (servidor no Brasil) com o data-api.binance.vision de reserva,
// voltando ao api.binance.com 30 min depois de uma falha; com o Gráfico desligado não há histórico nem
// velas no stream; na partida o WebSocket espera o NTP (até 15 s) para o histórico vir antes; pilha da
// BearSSL reservada na partida (menos fragmentação); volta do loop com P99,9.
// 0.5.0: cliente TLS próprio e enxuto (tls_enxuto.cpp: só ECDHE-RSA-AES128-GCM-SHA256, o que os
// quatro servidores da Binance usam; medido com ferramentas/medir_binance.py); buffer de recepção
// começa em 4 KB (+325 B da BearSSL) e o histórico vem em páginas de 16 velas; quando um registro
// não cabe, o log diz o tamanho exato e o IP, e o buffer sobe direto para o nível em que ele cabe.
// 0.4.8: histórico volta a começar pelo data-api.binance.vision; brilho limitado a 50% com a CPU a
// 160 MHz; depois do logo, a primeira tela só aparece quando já tem dados (sem a tela "aguardando");
// buffer TLS de 16 KB só com heap para isso; loop com P99.
// 0.4.7: Diagnóstico com P50/P95 e extremos (estat.h): tensão de alimentação do chip, volta do loop,
// desenho, handshake, heap livre e sinal; maior silêncio da Binance; histórico troca de endereço na
// hora quando um falha (sem esperar 30 s) e o erro mostra o código TLS.
// 0.4.6: senha aleatória por aparelho (página, OTA e rede BTC-Clock), mostrada na página ao ser
// gerada e na tela do relógio quando é preciso entrar em emergência; CPU 80/160 MHz na configuração
// (o core forçava 80 MHz a cada volta do loop) e frequência medida; histórico tenta de novo na hora
// quando o buffer TLS precisa subir (e não sobe dois níveis de uma vez).
// 0.4.5: WebSocket começa por data-stream.binance.vision e o histórico por api.binance.com (cada um
// com o outro endereço de reserva); DNS com 2 tentativas; teste de 160 MHz pela página (até reiniciar);
// Serial só de envio (sem o buffer de recepção no heap).
// 0.4.3: tela "em configuração" com alguém na rede BTC-Clock; senha padrão da página = da rede;
// histórico em páginas de 20 velas; buffer TLS 6→8→16 KB por endereço; log em anel de 1,5 KB;
// buffers da configuração só durante o uso; paleta na cena; sem a fonte GLCD; lwIP lm2n.
// 0.4.2: telas de partida e sem Wi-Fi (rede BTC-Clock), vigia de 30 min, página reorganizada.
// 0.4.1: só WebSocket para a cotação (2 servidores, troca sozinho após 3 falhas); histórico com
// endereço reserva; buffer TLS de 16 KB só por endereço e só quando funciona; sem telas de teste
// nem escolha da inicialização (sempre a do original); /update pede confirmação.
// 0.4.0: ~20 velas por período (3 h e 6 h com velas de 5 min agrupadas em 10 e 20 min).
// 0.3.1: menos flash e memória (textos na flash com PSTR, página em gzip, sem printf/strtod
// de ponto flutuante, buffers grandes fora da pilha), períodos 3 h/6 h/1 dia/5 dias,
// histórico que falha tenta de novo sozinho, telas ligadas/desligadas por caixa de marcação.
//
// Regras do projeto (context.md, Decisão 17):
//  - LittleFS não é montado (os recursos do original ficam intactos para a volta).
//  - Na flash, só a OTA e a configuração (config.h): no setor da EEPROM do original, depois
//    dos 512 B dele, só ao "Salvar" (senha e Wi-Fi: ao trocar). Os 512 B do original nunca
//    mudam (são regravados idênticos quando o setor precisa ser apagado, a cada 12 gravações).
//    Config do Wi-Fi do SDK nunca é gravada (persistent false).
//  - Rede de emergência sempre com WPA2. Interface web sempre com senha.
//
// Compilação: core esp8266 3.1.2 (0.7.8: sem TFT_eSPI; o compilar.sh ainda a baixa, sem usar). FQBN:
//  esp8266:esp8266:generic:eesz=4M3M,FlashMode=dio,FlashFreq=40,
//  sdk=nonosdk_190703,xtal=80,ip=lm2n,exception=disabled,ssl=all
//  (ip=lm2n desde a 0.4.3: lwIP sem encaminhamento/NAT/fragmentação, ~10 KB a menos de flash;
//   com TCP_MSS 536 não há pacote fragmentado. Para voltar: ip=lm2f)
//  e a propriedade  --build-property "build.float="  (tira o printf/scanf de ponto flutuante
//  que o core força; ~16 KB). O código não usa %f/%g nem strtod: não reintroduzir.
// Fontes da tela (fontes.h): ferramentas/gerar_fontes.py. Página web (pagina.h, gzip):
//  editar ferramentas/pagina.html e rodar ferramentas/gerar_pagina.py.
// Testes no PC: ferramentas/teste_tela.cpp, teste_grafico.cpp (desenho), teste_ws.cpp (WebSocket),
// teste_velas.cpp (histórico, stream e leitor de números; antes rodar extrair_trechos.py),
// teste_graficos.cpp (0.6.5: graficos.h), teste_dia.cpp (0.6.5: variação no dia; antes rodar extrair_dia.py)
// e teste_lote.cpp (0.6.6: lote do histórico em passos; antes rodar extrair_lote.py).

#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <Updater.h>                 // 0.6.9: OTA própria (sem a ESP8266HTTPUpdateServer)
#include <flash_hal.h>               // 0.7.4: FS_start (onde o Updater grava a imagem nova)
#include "tls_enxuto.h"
#include "lcd.h"                      // 0.7.8: driver próprio da tela (no lugar da TFT_eSPI)
#include <coredecls.h>
#include <time.h>
#include <stdarg.h>
#include "tela.h"
#include "ws.h"
#include "config.h"
#include "anel.h"
#include "estat.h"
#include "dns_simples.h"
#include "graficos.h"
#include "pares.h"                     // 0.7.6
#include <WiFiUdp.h>
#include <lwip/dns.h>
#include "atualizacao.h"                 // 0.7.2
#include "chave_publica.h"               // 0.7.2: chave pública das atualizações (gerar_chave.py)
ADC_MODE(ADC_VCC);   // 0.4.7: o ADC mede a alimentação do chip (VDD3P3); o pino A0 não é usado
extern "C" {
#include "user_interface.h"
size_t umm_free_heap_size_min(void);       // mínimo do heap (UMM_STATS_FULL)
size_t umm_get_oom_count(void);            // pedidos de memória recusados
}

// ---------------------------------------------------------------------------
// Configuração fixa (a página de configuração entra na fase 4)
// ---------------------------------------------------------------------------
#define FW_NOME   "BTC Clock"
#define FW_VERSAO "0.8.7"
// Variantes (0.7.9; 0.8.0: nomes e canais unificados). Variante = canal de atualização:
//  - Estável (-DESTAVEL=1, build/compilar.sh ... estavel): sem o Diagnóstico, log só de eventos, estatísticas vazias
//    (estat.h), página sem as partes de diagnóstico (pagina.h). Atualiza pela release "latest" (manifest.txt).
//    "BTC Clock 0.8.0" no binário. A volta ao Desenvolvimento é manual (página /update).
//  - Desenvolvimento: tudo. Atualiza pela release "teste" (manifest_dev.txt). "BTC Clock 0.8.0 dev" no binário.
//    Pode passar à Estável pela página (Atualizações → Variante).
// As duas usam a MESMA configuração salva: trocar de variante não perde nada.
#ifndef ESTAVEL
#define ESTAVEL 0
#endif
#define DIAG (!ESTAVEL)                     // código só do desenvolvimento: if (DIAG) { ... } some na Estável
#if ESTAVEL
#define FW_VAR ""
#else
#define FW_VAR " dev"                       // "BTC Clock 0.8.0 dev" no binário, no status e na página /update
#endif

static const char ADMIN_USER[] = "admin";

static const char AP_SSID[]    = "BTC-Clock";     // rede de configuração, só se o Wi-Fi falhar
static const char AP_IP[]      = "192.168.4.1";   // padrão do softAP do ESP8266
// Senha: aleatória por aparelho (0.4.6), a mesma para a página, a OTA e a rede BTC-Clock (WPA2, nunca
// aberta). Gerada no primeiro uso, no "Restaurar padrão" e pelo botão da página; mostrada na página
// quando é gerada e na tela do relógio sempre que é preciso entrar em emergência (rede BTC-Clock).
// Ver a tela é seguro: quem a vê está diante do relógio (e com acesso físico a flash já é legível).
// 0.6.9: o firmware não tem nenhuma senha escrita nele (saiu a "relogio1234", padrão até a 0.4.5).
static const char HOSTNAME[]   = "relogio-btc";
static const char FUSO[]       = "<-03>3";        // Brasília, sem horário de verão
// 0.5.3: o servidor por IP vem primeiro. O lwIP tenta os servidores em ordem, e um pedido sem resposta
// só é refeito 15 s depois: com um nome primeiro, a consulta de DNS (o roteador não responde a 1ª
// consulta de nomes novos) atrasava a hora certa além dos 15 s que o WebSocket espera na partida.
static const char NTP1[]       = "200.160.0.8";   // a.ntp.br por IP
static const char NTP2[]       = "a.st1.ntp.br";
static const char NTP3[]       = "pool.ntp.org";

// Histórico das velas (REST). O 1º é o da partida; a cada falha passa ao outro e fica no que funcionar.
// 0.4.5 (Leon): api.binance.com primeiro; data-api.binance.vision vira a reserva (na 0.4.4 o
// data-api.binance.vision não resolveu no DNS da rede dele). Separado do WebSocket, que começa pelo .vision.
// 0.5.3 (Leon): o preferido é escolhido na página (histPref); os outros são as reservas, na ordem da lista.
// api-gcp e api1–api4 não foram medidos pelo medir_binance.py (cifra/certificado): se não conectarem,
// a reserva cobre e o log mostra o erro.
// 0.5.6: ordem pelo bench_binance.py na rede do Leon (25/11): api.binance.com (Brasil, ~0,4 s no PC),
// api-gcp (~0,6 s), e os do Japão (~1,04 s, empatados): data-api.binance.vision antes dos api1–4 por ser
// outra estrutura (outro domínio), o que vale mais como reserva que 10 ms de diferença.
static const char* const HOSTS_HIST[] = {"api.binance.com", "api-gcp.binance.com", "data-api.binance.vision",
                                         "api1.binance.com", "api2.binance.com", "api3.binance.com", "api4.binance.com"};
#define N_HIST (sizeof HOSTS_HIST / sizeof HOSTS_HIST[0])
// 0.5.1 (Leon): api.binance.com é o primário (servidor no Brasil: handshake de ~50 ms no PC contra
// ~545 ms dos outros, no Japão) e o data-api.binance.vision a reserva. Cada busca começa pelo primário;
// depois de uma falha nele, usa a reserva por HIST_VOLTA_MS e então volta a tentar o primário.
// (0.4.5–0.4.7: com o cliente TLS do core o api.binance.com mandou registros > 8 KB; a 0.5.0 mostra o
// tamanho exato se acontecer de novo.)
#define HIST_VOLTA_MS (30UL * 60000UL)       // vale também para o WebSocket voltar ao preferido (0.5.3)
static uint32_t histPrimarioFalhouMs = 0;  // 0 = o preferido não falhou (ou já voltou)
static uint8_t  histPref = 0;              // preferido (configuração)
static uint8_t  histReserva = 1;           // próxima reserva a usar (gira entre as que não são o preferido)
static uint8_t proximoHist(uint8_t i) { do { i = (uint8_t)((i + 1) % N_HIST); } while (i == histPref); return i; }

// Períodos do gráfico: intervalo da vela na Binance, nº de velas, duração (s), rótulo
// intervalo = vela da Binance; seg = vela mostrada (múltiplo do intervalo: velas agrupadas)
// 0.7.7: textos dentro da estrutura e a tabela na flash (PROGMEM); leitura por PER(i), uma cópia na pilha
struct Periodo { char id[4]; char intervalo[4]; uint8_t n; uint32_t seg; uint8_t mult; char rotulo[18]; };
// Intervalos válidos na Binance: 1m 3m 5m 15m 30m 1h 2h 4h 6h 8h 12h 1d 3d 1w 1M
// ("3h" NÃO existe: o histórico dava HTTP 400 e o stream não mandava velas).
// ~20 velas por período (Leon). 10 min não existe na Binance: agrupa velas de 5 min.
// A configuração guarda a POSIÇÃO nesta tabela: períodos novos entram no fim (a ordem da página é outra).
// 0.6.0: 6 h passou de 18 velas de 20 min (75 velas de 5 min, 5 pedidos) para 24 de 15 min (24 velas,
// 2 pedidos, sem agrupar); entraram 1 h (20 de 3 min) e 12 h (24 de 30 min), ambos sem agrupar.
// 0.6.1 (Leon): 3 h (18 de 10 min = 37 velas de 5 min, 3 pedidos) virou 4 h com 16 de 15 min: 1 pedido.
// Nenhum período agrupa mais velas (mult 1 em todos); o agrupamento continua no código.
// 0.6.2 (Leon): sai o 5 dias (a posição 3 passa a ser o 3 dias, o mais parecido, para quem tinha 5 dias
// salvo); entram 2 h (24 de 5 min) e 1 semana (21 de 8 h). Todos com até 2 pedidos de 16 velas.
static const Periodo PERIODOS[] PROGMEM = {
  {"4h", "15m", 16, 900, 1, "4 H · 15 MIN"},
  {"6h", "15m", 24, 900, 1, "6 H · 15 MIN"},
  {"1d", "1h", 24, 3600, 1, "1 DIA · 1 H"},
  {"3d", "4h", 18, 14400, 1, "3 DIAS · 4 H"},
  {"1h", "3m", 20, 180, 1, "1 H · 3 MIN"},
  {"12h", "30m", 24, 1800, 1, "12 H · 30 MIN"},
  {"2h", "5m", 24, 300, 1, "2 H · 5 MIN"},
  {"7d", "8h", 21, 28800, 1, "1 SEMANA · 8 H"},
};
#define N_PERIODOS (sizeof PERIODOS / sizeof PERIODOS[0])
static inline Periodo PER(uint8_t i) { Periodo p; memcpy_P(&p, &PERIODOS[i], sizeof p); return p; }
#define PERIODO_PADRAO 2            // 1 dia
#define MAX_VELAS  MAX_VELAS_GRAF   // maior n da tabela (24; tela.cpp: MAX_RETANGULOS = 2 por vela + 3)
#define DUR_PRINCIPAL_S 20          // rodízio
#define DUR_GRAFICO_S   10           // 0.6.5: a mesma para cada gráfico
#define FUSO_S (-3 * 3600)          // Brasília (FUSO), para a meia-noite local
#define HIST_ESPERA_MIN_MS 30000UL  // histórico que falhou: nova tentativa em 30 s, 1, 2, 4... até 10 min
#define HIST_ESPERA_MAX_MS 600000UL

// WebSocket (como o BTC Status). 0.4.5 (Leon): data-stream.binance.vision:443 primeiro e
// stream.binance.com:9443 de reserva; troca depois de WS_FALHAS_TROCA falhas seguidas e fica no que funcionar.
// 0.5.3 (Leon): preferido escolhido na página (wsPref); stream.binance.com também na porta 443.
// O mesmo texto para as duas portas: o nível do buffer TLS e o último IP são por endereço (ponteiro).
struct ServidorWs { const char* host; uint16_t porta; };
static const char H_STREAM[] = "stream.binance.com";
static const ServidorWs SERVIDORES_WS[] = {{"data-stream.binance.vision", 443}, {H_STREAM, 9443}, {H_STREAM, 443}};
#define N_WS (sizeof SERVIDORES_WS / sizeof SERVIDORES_WS[0])
// caminho: /stream?streams=btcbrl@miniTicker (0.6.5: sem velas no stream; montado em abrirWs)

#define LIMITE_ATRASO_S    120      // sem confirmação além disso → indicador de atraso na tela
#define PRAZO_REDE_MS      6000
// 0.7.3 (Leon): a sonda sai depois de 15 s SEM CONFIRMAÇÃO (cotação ou resposta à sonda; os pings da
// Binance, a cada ~20 s, não contam) e a conexão cai se ela não for respondida em 10 s. Até a 0.7.2: sonda
// após 5 s sem nenhum quadro e queda após 10 s sem nenhum quadro; como os pings zeravam essa contagem, uma
// conexão que só mandava pings ficou 4 min sem cotação (0.7.1, 01/12), e as sondas eram ~85% do enviado.
#define WS_SONDA_MS        20000    // sem confirmação → LIST_SUBSCRIPTIONS (0.7.6: era 15 s); 0.7.7: o mínimo
#define WS_SONDA_MAX_MS    60000    // 0.7.7: o intervalo sobe até aqui com os pares parados (wsSondaIntMs)
#define WS_SONDA_SOBE_MS   10000    // sonda respondida sem cotação desde a anterior: +10 s
#define WS_SONDA_DESCE_MS   2000    // cotação que chegou com folga (antes da metade do intervalo): -2 s
#define WS_SONDA_PRAZO_MS  10000    // sonda sem resposta → queda
#define WS_SILENCIO_MS     30000    // nenhum quadro (nem ping) → queda (0.7.6: era 25 s)
#define WS_ESPERA_MAX_MS   60000    // reconexão: 1 s → 60 s, ×(0,5–1)

#define PINO_LUZ        5            // luz de fundo, PWM ativo em nível baixo
#define PINO_GPIO4      4            // entrada do botão/toque no original (sem peça)
#define EEPROM_FLASH    0x3FB000UL   // setor da EEPROM do original
#define EEPROM_WIFI_OFS 240          // SSID 240–271, senha 272–335
#define RTC_OFS         64           // blocos de 4 B; os primeiros 128 B são da OTA
#define RTC_MAGICO      0x53445042UL // "SDPB"
#define TAM_V118        489504UL     // SDP_V1.1.8_fixwifi.bin (volta ao original)
#define TAM_FASE0       448128UL     // SDP_Btc_fase0.bin: ponte de volta validada
// OTA: firmware atual + novo, cada um arredondado a setores de 4 KB, cabem em 1 MB.

// Tabela de inicialização da tela do firmware original: SDP_V1.1.8_fixwifi.bin
// (MD5 2ba886c2a923166b58a1d54c5e4dd648), 101 bytes em 0x6A610. Formato Adafruit:
// nº de comandos; cada um: comando, nº de parâmetros (bit 7 = espera depois),
// parâmetros, [espera em ms; 255 = 500 ms]. Difere da TFT_eSPI em LCMCTRL (0x2C, com
// XBGR: por isso o MADCTL 0x00 do original dá cores certas), VCOMS, VRHS, gama e GATECTRL.
static const uint8_t INIT_ORIGINAL[] PROGMEM = {
  0x14, 0x11,0x80,0xFF, 0x3A,0x81,0x55,0x0A, 0x36,0x01,0x00, 0x2A,0x04,0x00,0x00,0x00,0xF0,
  0x2B,0x04,0x00,0x00,0x00,0xF0, 0xB2,0x05,0x0C,0x0C,0x00,0x33,0x33, 0xB7,0x01,0x35,
  0xBB,0x01,0x1F, 0xC0,0x01,0x2C, 0xC2,0x01,0x01, 0xC3,0x01,0x12, 0xC4,0x01,0x20,
  0xC6,0x01,0x0F, 0xD0,0x02,0xA4,0xA1,
  0xE0,0x0E,0xD0,0x08,0x11,0x08,0x0C,0x15,0x39,0x33,0x50,0x36,0x13,0x14,0x29,0x2D,
  0xE1,0x0E,0xD0,0x08,0x10,0x08,0x06,0x06,0x39,0x44,0x51,0x0B,0x16,0x14,0x2F,0x31,
  0xE4,0x03,0x1D,0x00,0x00, 0x21,0x80,0x0A, 0x13,0x80,0x0A, 0x29,0x80,0xFF
};

// ---------------------------------------------------------------------------
// Estado
// ---------------------------------------------------------------------------
// 0.6.7: fila de conexões da página limitada no firmware. Com ip=lm2n o lwIP vem sem
// TCP_LISTEN_BACKLOG (LWIP_FEATURES=0) e o begin(porta, backlog) não tem efeito: as conexões
// que chegam enquanto o servidor atende outra ficam na lista _unclaimed, cada uma com o pedido
// recebido (~1 KB com o cabeçalho da senha). podar() fecha com RST as que passam do limite,
// liberando na hora a conexão e o que ela recebeu (o navegador recebe "conexão recusada").
#include "lwip/tcp.h"
#include <include/ClientContext.h>
class ServidorLimitado : public WiFiServer {
public:
  using WiFiServer::WiFiServer;
  uint8_t podar(uint8_t max) {               // devolve quantas fechou
    ClientContext* c = _unclaimed;
    for (uint8_t i = 1; c && i < max; i++) c = c->next();
    if (!c) return 0;
    ClientContext* resto = c->next();
    c->next(nullptr);
    uint8_t n = 0;
    while (resto) {
      ClientContext* prox = resto->next();
      resto->next(nullptr);
      resto->ref(); resto->abort(); resto->unref();   // unref com 0 apaga o contexto
      resto = prox; n++;
    }
    return n;
  }
};
esp8266webserver::ESP8266WebServerTemplate<ServidorLimitado> server(80);
#define WEB_MAX_ESPERA   2                 // conexões esperando além da que está sendo atendida
#define WEB_HEAP_MIN  6144                 // abaixo disso a página recebe 503 (exceto reiniciar e /update)
static uint32_t webCortadas = 0, webRecusas = 0, webRecusaT = 0, webRecusaMs = 0;
static uint32_t webOutroSite = 0, webOutroSiteMs = 0;   // 0.6.9: pedidos de outro site recusados (403)
static char     webRota[28] = "", webRotaAnterior[ESTAVEL ? 1 : 28] = "", loopMaxRota[ESTAVEL ? 1 : 28] = "";   // 0.7.9: as 2 últimas só no Desenvolvimento   // 0.6.9: rota da volta
static uint32_t voltaLongaLogMs = 0;
// 0.7.5: resposta da página com prazo total (navegador que não lê não segura mais o loop)
#define WEB_PARTE_MS   1500                // prazo por parte (o core usa 5 s: HTTP_MAX_SEND_WAIT)
#define WEB_ENVIO_MS   2000                // resposta inteira; passou disso, a conexão é cortada
static uint32_t webEnvioMs = 0, webCortesEnvio = 0;
static bool     webEnvioCortado = false, webEnvioIniciado = false;
TlsEnxuto tls;                     // uma conexão TLS por vez (memória): WebSocket ou histórico

static bool     redesenhar = true;
static uint8_t  brilho = 60;

enum OrigemWifi : uint8_t { W_NENHUMA, W_SDK, W_EEPROM, W_CFG };
static OrigemWifi origemWifi = W_NENHUMA;
static bool     modoAP = false;           // rede de configuração BTC-Clock ligada
static uint32_t semWifiDesdeMs = 0;        // desconectado desde (0 = conectado)
#define WIFI_TENTATIVA_MS   15000UL        // cada rede, na partida
#define WIFI_AP_APOS_MS     180000UL       // em uso: sem Wi-Fi por 3 min liga a rede de configuração
#define WIFI_REPETIR_MS     60000UL        // com a rede de configuração ligada: nova tentativa a cada 1 min
static char     redeTentada[33] = "";      // a última rede tentada (para a tela; 0.7.9: cópia, não ponteiro)
// 0.7.9: as credenciais do SDK e da EEPROM do original não ficam mais na RAM (196 B): lidas na hora (credencial())
static char     ssidCfg[33] = "", passCfg[65] = "";   // rede configurada pela web (fase 4)
static char     senhaWeb[33];                          // senha da web, da OTA e da rede BTC-Clock
static bool     senhaNaoVista = false;                 // gerada sem ninguém ver: tela mostra até o 1º login
static uint32_t senhaTelaDesdeMs = 0;
#define SENHA_TELA_MS (15UL * 60000UL)                 // a tela da senha nova fica no máximo 15 min por partida
// 0.6.9: senha na tela por 1 min quando a partida anterior foi desligada da tomada antes de 10 s
#define SENHA_REVELAR_MS 60000UL                      // 1 min (Leon; foi 3 min na 0.7.0)
#define PARTIDA_CURTA_MS 10000UL
static bool     senhaRevelar = false;
static uint32_t senhaRevelarDesdeMs = 0;
static int16_t  partidaIdx = -1;                       // posição desta partida no registro (-1 = sem)
static bool     partida10s = false;
static bool     senhaGerarNaPartida = false;           // sem senha válida salva: gerar quando o rádio ligar
static uint32_t apReconfigurarEm = 0;                  // senha trocada com a rede BTC-Clock ligada
static uint8_t  cpuMhz = 80;                           // 80 ou 160 (configuração)
// Troca de rede pela web: testa a nova; só salva se conectar, senão volta à anterior
static bool     wifiTestando = false;
static uint32_t wifiTesteDesdeMs = 0;
static char     testeSsid[33], testePass[65];
static char     wifiTesteResultado[64] = "";   // só da sessão (uma falha não é gravada)
static uint32_t wifiTesteFalhaT = 0;

// Configuração salva (config.h)
static uint32_t cfgSeq = 0, cfgCrcSalvo = 0, cfgCrcPadrao = 0;
static int8_t   cfgSlot = -1;
static bool     cfgExiste = false;
static char     cfgErro[48] = "";
static uint32_t cfgSalvaT = 0;             // quando foi salva (relógio de parede; 0 = sem hora)
static uint32_t wifiTrocaT = 0;            // última troca de Wi-Fi feita pela página

// Proteção de tela: passada rápida por todas as cores na tela inteira
#define PROT_PASSO_MS 50
static bool     protLiga = false;
static uint16_t protMin = 60;
static uint8_t  protS = 10;               // 0.7.2: fixo (Leon); o campo da configuração fica, sem uso
#define PROT_S_FIXO    10
#define PROT_VERIF_MAX_MS 30000UL         // 0.7.2: passada com verificação: até a conexão voltar, no máximo 30 s
#define PROT_PISCA_MS  1200UL             // "Procurando atualizações": 1 s visível, 0,2 s apagado
#define PROT_PISCA_ON  1000UL
#define FAIXA_Y0 100                      // faixa do texto na passada com verificação
#define FAIXA_Y1 139
static bool     protVerif = false;        // esta passada faz a verificação
static int8_t   protPiscaVisivel = -1;    // último estado desenhado da faixa (-1 = nenhum)
static uint32_t protProximaMs = 0, protPassoMs = 0, protInicioMs = 0, protVezes = 0;
static int16_t  protPasso = -1;           // -1 = parada

// 0.7.2: atualização pelo GitHub (verificação; a instalação entra na 0.7.4)
static const char GH_HOST[] = "github.com";
// 0.8.0: variante = canal. Estável: releases/latest/download/manifest.txt; Desenvolvimento:
// releases/download/teste/manifest_dev.txt. O relógio lê o da variante que vai instalar (a própria, ou a
// Estável quando a página do Desenvolvimento pede a troca).
static const char GH_ESTAVEL[] PROGMEM = "/AlexLucs/BTC-Clock/releases/latest/download/";
static const char GH_TESTE[] PROGMEM = "/AlexLucs/BTC-Clock/releases/download/teste/";
static bool atuAlvoEst = ESTAVEL;          // variante a instalar (true = Estável)
static bool atuTrocaVar = false;           // 0.7.9: este modo atualização troca de variante (aceita a mesma versão)
static char     ghHostB[64] = "";          // servidor de arquivos (host do Location); um ponteiro fixo
#define ATU_INTERVALO_S  (7UL * 86400UL)   // 0.8.3: uma verificação por semana (Leon; era a cada 24 h)
#define ATU_GRAVAR_S     86400UL           // 0.8.3: hora da verificação regravada na flash no máximo 1 vez por dia
#define ATU_PRIMEIRA_MS  (10UL * 60000UL)  // sem a hora da anterior (ficou sem energia): 10 min depois de ligar
#define ATU_REPETIR_MS   (60UL * 60000UL)  // verificação que falhou: de novo depois de 1 h
#define ATU_SORTEIO_MS   (60UL * 60000UL)  // proteção desligada: momento sorteado em até 1 h depois de vencer
#define ATU_LOC_MAX      1100              // Location do github.com: até ~940 B (medido em 01/12)
#define ATU_SALTOS       5
enum AtuEstado : uint8_t { AT_NUNCA, AT_EM_DIA, AT_NOVA, AT_ERRO };
static bool     atuLiga = true, atuAuto = false;   // configuração (opcoes)
static bool     atuTesteCfg = false;       // 0.8.0: opção antiga de canal: guardada como veio (o canal é a variante)
static bool     atuPendente = false, atuManual = false, atuVerificando = false;
static AtuEstado atuEstado = AT_NUNCA;
static uint32_t atuUltimaT = 0;            // última verificação que respondeu (s, relógio de parede; na RTC)
static uint32_t atuTentT = 0;              // última tentativa (s)
static uint32_t atuFalhaMs = 0, atuFeitaMs = 0, atuSorteioMs = 0, atuDurMs = 0, atuVezes = 0, atuFalhas = 0;
static Manifesto atuM;                     // versão encontrada (válida quando atuEstado == AT_NOVA)
static char     atuErro[80] = "";
static bool     atuCabe = true;
// 0.8.3: o que está gravado na configuração salva sobre a última verificação (juntarConfig repete estes
// valores, para a página não acusar mudança sem salvar); atualizados só por gravarVerificacao()
static uint32_t atuSalvoT = 0;
static uint8_t  atuSalvoVer[3] = {0, 0, 0};
static bool     modoSeguro = false;        // 0.7.2: 3 travamentos seguidos antes de 60 s
static uint32_t atuInstalarEm = 0;         // 0.7.4: pedido de instalação (reinicia em modo atualização)
static uint32_t travasSeguidas = 0;
#define TRAVAS_MODO_SEGURO 3
#define TRAVA_ZERA_MS 60000UL
static uint32_t quedasWifi = 0;
static uint32_t ultimaTentativaWifi = 0;
static WiFiEventHandler hConectou, hCaiu, hIp;

// 0.5.8: tempo passado desde um instante marcado como "millis() | 1" (o "| 1" só garante que 0 fique
// livre para "nunca"). Com millis() par, a marca fica 1 ms NO FUTURO; logo depois, millis() - marca dá
// 4.294.967.295 e qualquer "passou menos de X?" respondia não. Era a causa do WebSocket abrindo antes do
// histórico em metade das partidas (o log da 0.5.7 mostrou "Wi-Fi há 4294967 s"). Aqui uma marca até 1 s
// no futuro conta como 0 (intervalos reais de até ~49 dias continuam valendo).
static uint32_t desde(uint32_t marca) { uint32_t d = millis() - marca; return d > 0xFFFFFC17UL ? 0 : d; }
static bool     ntpOk = false;
static uint32_t ntpSincronias = 0, ntpUltimaMs = 0;

static uint32_t loopUltimo = 0;
// Estatísticas do Diagnóstico (estat.h; ~0,6 KB fixos, fora do heap dinâmico: não fragmenta)
static Estat<68> stLoop(32, 0);            // volta do loop, µs (log: 32 µs a ~4 s)
static Estat<36> stDesenho(2048, 0);       // desenho da tela, µs (log: 2 ms a ~1 s)
static Estat<28> stHandshake(64, 0);       // handshake TLS do WebSocket, ms (log: 64 ms a ~8 s)
static Estat<28> stHandshakeHist(64, 0);   // handshake TLS do histórico, ms (servidores diferentes)
static Estat<40> stDns(2, 0);              // resolução de nomes, ms (log: 2 ms a ~2 s)
static Estat<71> stVcc(2900, 10);          // alimentação do chip, mV (2,90 a 3,60 V, faixas de 10 mV)
static Estat<64> stHeap(8192, 512);        // heap livre, B (8 a 40 KB, faixas de 512 B), 1 por segundo
static Estat<36> stRssi(-100, 2);          // sinal, dBm (faixas de 2 dB), 1 por segundo
static uint32_t blocoMin = UINT32_MAX;     // maior bloco livre: o menor visto (amostras de 1 s)
// 0.6.4: hora do heap mínimo e do menor bloco, e o que aconteceu na volta do loop em que foram vistos.
// Hora guardada como s desde 1970 (0 = sem NTP ainda) mais a marca millis() | 1, para dar a hora
// certa depois que o NTP chegar. Mínimos novos abaixo de MEM_LIMITE_LOG vão ao log (a cada 512 B a menos).
enum : uint8_t { MV_WEB = 1, MV_HIST = 2, MV_WS = 4, MV_TELA = 8 };
static uint8_t  memVolta = 0;              // o que esta volta do loop fez (página, histórico, conexão do WS)
#define MEM_LIMITE_LOG 8192
static uint32_t heapMinVisto = UINT32_MAX, heapMinT = 0, heapMinMs = 0, heapLogAbaixo = MEM_LIMITE_LOG;
static uint32_t blocoMinVisto = UINT32_MAX, blocoMinT = 0, blocoMinMs = 0, blocoLogAbaixo = MEM_LIMITE_LOG;
static uint8_t  fragMax = 0;
static Estat<64> stFrag(0, 1);             // 0.6.5: fragmentação, % (faixas de 1%, 0 a 63), 1 por segundo
static uint32_t fragMaxT = 0, fragMaxMs = 0;   // 0.6.5: hora da fragmentação máxima (como a do heap mínimo)
// 0.6.5: volta do loop mais longa, com hora e o que aquela volta fez (MV_*)
static uint32_t loopMaxUs = 0, loopMaxT = 0, loopMaxMs = 0;
static uint8_t  loopMaxCtx = 0, memVoltaAnterior = 0;
static uint32_t silencioMaxMs = 0;         // maior intervalo entre confirmações da Binance
static uint32_t amostraMs = 0;
static uint32_t boots = 0;
static uint32_t reiniciarEm = 0;
static uint32_t desenhoUs = 0;

// Cotação
static uint8_t  servidorWs = 0;          // em uso; troca sozinho depois de falhas seguidas (WS_FALHAS_TROCA)
static uint8_t  wsPref = 0;              // preferido (configuração, 0.5.3)
static uint32_t wsSaiuPrefMs = 0;        // quando saiu do preferido (volta a ele depois de HIST_VOLTA_MS)
static uint8_t  wsFalhasServidor = 0;
// 0.6.3: reserva que funcionava, enquanto o preferido é testado de novo (-1 = nenhum teste). Se o
// preferido não conectar ou cair em menos de 60 s, volta na hora a ela (sem as 3 falhas da troca normal).
static int8_t   wsTesteVolta = -1;
// "stream.binance.com:9443"; só a porta 443 fica implícita. Buffer próprio: um uso por linha.
static const char* nomeWs(uint8_t i) {
  static char b[40];
  if (SERVIDORES_WS[i].porta == 443) return SERVIDORES_WS[i].host;
  snprintf_P(b, sizeof b, PSTR("%s:%u"), SERVIDORES_WS[i].host, SERVIDORES_WS[i].porta);
  return b;
}
static uint8_t  hostHist = 0;            // HOSTS_HIST em uso; troca quando o histórico falha
static bool     temDado = false;           // 0.7.7: alguma cotação já chegou (de qualquer par); os preços ficam em parCot
static uint32_t ultimoOkMs = 0;           // última confirmação (cotação ou resposta à sonda)
static char     ultimoErro[112] = "";
static uint32_t falhasSeguidas = 0, falhaDesdeMs = 0;

// TLS
// Buffer de recepção do TLS por endereço (tamanho de dados; a BearSSL usa mais 325 B): começa em
// 4 KB e sobe para 6, 8 ou 16 KB só quando o servidor manda um registro maior (erro BR_ERR_TOO_LARGE);
// desde a 0.5.0 o tamanho exato do registro é conhecido e o buffer sobe direto para o nível em que ele
// cabe. Se nem com 16 KB conectar (memória), volta a 8 KB. Cada endereço guarda o seu nível até reiniciar.
// Medido (24/11/2026): handshake até 3.807 B; 16 velas ~3,6 KB; 20 velas até 4.388 B; WebSocket < 0,4 KB.
// (0.4.0: qualquer erro de TLS fixava 16 KB para TODAS as conexões até reiniciar.)
#define TLS_ERR_GRANDE 6                  // BR_ERR_TOO_LARGE
#define N_NIVEIS 4
static const uint16_t TAM_RX[N_NIVEIS] = {4096, 6144, 8192, 16384};
static const char* tlsHost = "";          // endereço da conexão atual
static char     ipTls[16] = "";           // IP usado nessa conexão (diagnóstico)
static uint16_t rxTls = 4096;             // buffer da conexão atual (para o status)
static uint16_t regMaiorVisto = 0;        // maior registro TLS recebido desde a partida
static const char* regMaiorHost = "";
// Endereços já vistos (os da Binance: 2 do WebSocket + 7 do histórico): nível do buffer TLS (índice de
// TAM_RX) e o último IP que conectou (reserva do DNS, 0.5.2)
#define N_HOSTS 12                         // 0.7.2: + github.com e o servidor de arquivos
static const char* hostsNivel[N_HOSTS];
static uint8_t  nivelHost[N_HOSTS], nHostsNivel = 0;
static uint32_t ipHost[N_HOSTS];          // último IP que conectou (0 = nenhum)
static uint8_t indiceHost(const char* h) {
  for (uint8_t i = 0; i < nHostsNivel; i++) if (hostsNivel[i] == h) return i;
  uint8_t i = nHostsNivel < N_HOSTS ? nHostsNivel++ : N_HOSTS - 1;
  hostsNivel[i] = h; nivelHost[i] = 0; ipHost[i] = 0;
  return i;
}
static uint8_t& nivelDe(const char* h) { return nivelHost[indiceHost(h)]; }
static uint32_t conexoesTls = 0, handshakeMs = 0, handshakeHistMs = 0;
static uint32_t heapAntesTls = 0, heapComTls = 0, blocoComTls = 0;

// REST
#define WS_FALHAS_TROCA 3                 // falhas seguidas num servidor do WebSocket: passa ao outro

// Gráfico
// 0.6.5: até MAX_GRAF gráficos (graficos.h), sempre em ordem de duração; graficosMask = os marcados
static Grafico  graf[MAX_GRAF];            // zerado (BSS): montarGraficos preenche na partida (carregarConfig)
static uint8_t  nGraf = 0, grafAtivo = 0;
static uint8_t  graficosMask = 0;
struct Acumulo { uint32_t baseT; float prefH, prefL; };   // ver acumular()
static bool     precisaHistorico = true;   // algum gráfico sem histórico (graf[].precisa)
static uint32_t historicoOk = 0, historicoFalha = 0, historicoMs = 0, historicoMsMax = 0, velasPeloPreco = 0;
static char     historicoQuando[20] = "-";
static uint8_t  loteGraficos = 0, lotePedidos = 0, lotePedidosAgora = 0;   // 0.6.5: último lote do histórico
static uint16_t loteVelas = 0;
static bool     loteAbertura = false;
// 0.6.5: variação no dia (desde 00:00 local). A abertura vem do 1º miniTicker depois da meia-noite (com o
// stream aberto e sem buraco), das velas já carregadas (vela de até 1 h que começa às 00:00) ou de um
// pedido da vela de 1 h das 00:00 na conexão do histórico (partida, ou WebSocket fora na virada).
static bool     varDia = false, intercalar = false;
enum : uint8_t { AB_NENHUMA, AB_STREAM, AB_VELAS, AB_HISTORICO };
static uint32_t aberturaDiaT = 0;          // meia-noite local do dia em curso (s, UTC; 0 = sem hora ainda)
static uint32_t aberturaPedidos = 0, aberturaFalhas = 0;
// 0.7.6: pares da Binance numa tabela de até MAX_PARES símbolos; as telas apontam para posições dela.
// 0.7.7: a Principal tem até 3 pares (princSlot, em rodízio) e cada gráfico tem o seu (graf[].par). Cada
// par tem a sua cotação e a sua abertura do dia (0.6.5, antes só da Principal).
static char     parSim[MAX_PARES][TAM_SIMBOLO] = {SIMBOLO_PADRAO};
struct Abertura { double v; uint8_t origem; bool espera, precisa; uint32_t esperaMs, quandoT, tickerT; };
struct ParCot { double preco, var24; bool temDado, inicialFeita; uint32_t cotacoes; InfoPar info; Abertura ab; };
static ParCot   parCot[MAX_PARES];
static uint8_t  nPrinc = 1, princSlot[MAX_PARES] = {0}, princAtivo = 0;
static uint32_t parSemPar = 0;             // mensagens de um par fora da tabela (descartadas)
static inline uint8_t slotPrincipal() { return princSlot[princAtivo < nPrinc ? princAtivo : 0]; }
static inline uint8_t slotGraf(uint8_t g) { return graf[g].par; }
static inline bool ehPrincipal(uint8_t slot) { for (uint8_t i = 0; i < nPrinc; i++) if (princSlot[i] == slot) return true; return false; }
static void atualizarInfoPares() { for (uint8_t i = 0; i < MAX_PARES; i++) infoPar(parSim[i], parCot[i].info); }

static void marcarHistorico() {            // todos os gráficos sem histórico (queda, Gráfico religado)
  for (uint8_t g = 0; g < nGraf; g++) graf[g].precisa = true;
  precisaHistorico = true;
}

// Rodízio das telas
enum TelaAtiva : uint8_t { T_PRINCIPAL, T_GRAFICO };
static TelaAtiva telaAtiva = T_PRINCIPAL;
static uint8_t  passoRodizio = 0xFF;       // 0.6.5: posição na sequência (seqRodizio); 0xFF = recomeçar
static uint16_t durPrincipalS = DUR_PRINCIPAL_S, durGraficoS = DUR_GRAFICO_S;
static bool     ligaPrincipal = true, ligaGrafico = true;   // desligar não apaga a duração
static void esquecerDnsRede();             // 0.7.6 (seção do DNS)
// Posições usadas pelas telas que contam: a Principal (sempre: o status e a variação do dia são dela) e os
// gráficos marcados (com o Gráfico ligado)
static uint8_t paresEmUso() {
  uint8_t m = 0;
  for (uint8_t i = 0; i < nPrinc; i++) m |= (uint8_t)(1u << princSlot[i]);
  if (ligaGrafico) for (uint8_t g = 0; g < nGraf; g++) m |= (uint8_t)(1u << slotGraf(g));
  return m;
}
static uint32_t proximoHistMs = 0;   // histórico que falhou: quando tentar de novo
static uint8_t  histFalhasSeguidas = 0;

// Buffer de trabalho compartilhado (pedidos HTTP/WebSocket e envio do status). Tudo roda
// no mesmo loop e nunca ao mesmo tempo; fora da pilha, que tinha só ~600 B de folga.
static char trabalho[320];
static uint32_t trocaTelaMs = 0;
static char     chaveGrafico[96] = "";

// WebSocket
static WsLeitor leitorWs;
static bool     wsAberto = false, wsFechar = false;
static uint32_t wifiOkDesdeMs = 0;         // Wi-Fi conectado desde (para esperar o NTP na partida)
static uint32_t ipDesdeMs = 0;             // último IP recebido (log do tempo até o NTP)
static uint32_t wsDesdeMs = 0, wsUltimaMsgMs = 0, wsSondaMs = 0, wsProximaMs = 0;
static uint32_t wsTentativas = 0, wsConexoes = 0, wsQuedas = 0;
static uint32_t wsTickers = 0, wsSondas = 0, wsRespostas = 0, wsPings = 0, wsDescartados = 0;
static uint32_t wsIdSonda = 0, wsMaiorConexaoS = 0;
static char     wsMotivoQueda[48] = "-";

// ---------------------------------------------------------------------------
// Log em RAM (buffer circular; nada vai para a flash)
// ---------------------------------------------------------------------------
// Linhas de tamanho variável num anel de 1,5 KB (~25 linhas); as mais antigas saem inteiras.
// (0.4.2: 20 linhas fixas de 144 B = 2.880 B, quase sempre metade vazias)
// 0.7.9: a Estável só com eventos (instalação, OTA, senha, rede, modo seguro, vigia, configuração): 384 B
static AnelTexto<ESTAVEL ? 384 : 1536> logAnel;

static void carimbo(char* out, size_t n) {
  time_t t = time(nullptr);
  if (ntpOk && t > 1700000000) {
    struct tm lt; localtime_r(&t, &lt);
    snprintf_P(out, n, PSTR("%02d/%02d %02d:%02d:%02d"), lt.tm_mday, lt.tm_mon + 1, lt.tm_hour, lt.tm_min, lt.tm_sec);
  } else {
    snprintf_P(out, n, PSTR("+%lus"), (unsigned long)(millis() / 1000));
  }
}

static void duracao(uint32_t s, char* out, size_t n);
static void kb(uint32_t bytes, char* out, size_t n);
static void horaEvento(uint32_t t, uint32_t ms, char* out, size_t n);

// Formatos na flash (PSTR): no ESP8266 um texto literal comum ocupa RAM.
#define registrar(f, ...) registrarP(PSTR(f), ##__VA_ARGS__)
// 0.7.9: linha de diagnóstico: some na Estável (nem os argumentos são avaliados)
#define registrarD(f, ...) do { if (DIAG) registrarP(PSTR(f), ##__VA_ARGS__); } while (0)
// 0.5.9: buffers de texto fora da pilha (estáticos) nas funções que ficam no fundo das chamadas
// (registrar, falha, histórico, WebSocket, status): a pilha mínima tinha caído a 784 B. Nenhuma delas
// é chamada de dentro dela mesma (não há yield no meio), então um buffer por função basta.
static void registrarP(PGM_P fmt, ...) {
  static char linha[150];
  linha[0] = '[';
  carimbo(linha + 1, 20);
  size_t k = strlen(linha);
  linha[k++] = ']'; linha[k++] = ' ';
  va_list ap; va_start(ap, fmt); vsnprintf_P(linha + k, sizeof linha - k, fmt, ap); va_end(ap);
  size_t n = strlen(linha);
  logAnel.acrescentar(linha, n);
}

// ---------------------------------------------------------------------------
// Memória RTC: contador de partidas que sobrevive a reinício sem gravar flash
// ---------------------------------------------------------------------------
// RTC: [mágico, partidas, reinícios pela vigia, motivo do último reinício pedido,
//       0.7.2: travamentos seguidos, hora da última verificação de atualização, reserva, mágico 0.7.2]
// (até a 0.7.1 só as 4 primeiras: as outras só valem com o 2º mágico, senão seriam lixo)
enum MotivoReinicio : uint32_t { MR_NENHUM, MR_WEB, MR_VIGIA, MR_OTA, MR_ATU,     // 0.7.4: MR_ATU = modo atualização
                                 MR_GIT_BOTAO, MR_GIT_AUTO };                     // 0.7.6: instalada pelo GitHub
static uint32_t reiniciosVigia = 0, motivoUltimo = MR_NENHUM;
#define RTC_N 27
#define RTC_MAGICO2 0x32373230UL           // "0272"
// 0.7.4: [6] pedido de instalação (RTC_ATU_PEDIDO), [8] mágico 0274, [9..24] resultado da última instalação
#define RTC_MAGICO3 0x34373230UL           // "0274"
#define RTC_ATU_PEDIDO 0x50555441UL        // "ATUP"
#define RTC_ATU_AUTO   0x41555441UL        // "ATUA" (0.7.6): o mesmo pedido, feito pela atualização automática
#define RTC_ATU_VAR_E  0x45565441UL        // "ATVE" (0.8.0): passar à Estável (pedido pela página do Desenvolvimento)
// 0.7.5: [25] dia (local, desde 1970) da última tentativa automática, [26] mágico 0275
#define RTC_MAGICO4 0x35373230UL           // "0275"
#define ATU_AUTO_H0 2                      // janela da instalação automática: 02:00 a 05:00
#define ATU_AUTO_H1 5
static uint32_t atuAutoDia = 0;
static bool modoAtualizacao = false;
static bool atuPedidoAuto = false;        // 0.7.6: o modo atualização veio da automática (motivo da partida)
static bool atuInstalarAuto = false;       // 0.7.6: o pedido em curso é da automática
static bool atuInstalarVar = false;        // 0.8.0: pedido de passar à Estável
static char atuInstMsg[64] = "";           // resultado da última instalação (sobrevive ao reinício, não à falta de energia)
// 0.8.2: a gravação pela página (/update) também registra. Antes de reiniciar grava "\x01<versão atual>" (a
// versão nova só é conhecida depois da partida); na partida seguinte (MR_OTA) vira "<nova> gravada pela página
// (antes <anterior>)". Gravação por USB-TTL (sem passar pela RTC conhecida) continua sem registro.
#define ATU_MSG_PAGINA '\x01'
static void atuGuardarMsg() {              // atuInstMsg → memória RTC [9..24]
  uint32_t r[RTC_N];
  ESP.rtcUserMemoryRead(RTC_OFS, r, sizeof r);
  memset(&r[9], 0, 64); memcpy(&r[9], atuInstMsg, strlen(atuInstMsg));
  ESP.rtcUserMemoryWrite(RTC_OFS, r, sizeof r);
}

static void contarBoot() {
  uint32_t r[RTC_N] = {0};
  ESP.rtcUserMemoryRead(RTC_OFS, r, sizeof r);
  if (r[0] != RTC_MAGICO) { memset(r, 0, sizeof r); r[0] = RTC_MAGICO; r[3] = MR_NENHUM; }
  if (r[7] != RTC_MAGICO2) { r[4] = r[5] = r[6] = 0; r[7] = RTC_MAGICO2; }
  if (r[8] != RTC_MAGICO3) { memset(&r[9], 0, 64); r[8] = RTC_MAGICO3; }
  memcpy(atuInstMsg, &r[9], 63); atuInstMsg[63] = 0;
  if (r[26] != RTC_MAGICO4) { r[25] = 0; r[26] = RTC_MAGICO4; }
  atuAutoDia = r[25];
  r[1]++;
  boots = r[1];
  reiniciosVigia = r[2];
  motivoUltimo = r[3];
  // 0.7.2: travamento = reinício que ninguém pediu (exceção, watchdog, ou reinício por software sem motivo
  // gravado: panic/abort do core). Desligar da tomada, OTA, página e vigia não contam e zeram a contagem.
  uint32_t mot = ESP.getResetInfoPtr()->reason;
  bool trava = mot == REASON_WDT_RST || mot == REASON_EXCEPTION_RST || mot == REASON_SOFT_WDT_RST ||
               (mot == REASON_SOFT_RESTART && r[3] == MR_NENHUM);
  r[4] = trava ? r[4] + 1 : 0;
  travasSeguidas = r[4];
  modoSeguro = r[4] >= TRAVAS_MODO_SEGURO;
  // 0.7.4: modo atualização só no reinício pedido para isso; o pedido vale uma vez (um travamento no modo
  // atualização leva à partida normal, no firmware atual)
  modoAtualizacao = !modoSeguro && (r[6] == RTC_ATU_PEDIDO || r[6] == RTC_ATU_AUTO || (!ESTAVEL && r[6] == RTC_ATU_VAR_E)) &&
                    mot == REASON_SOFT_RESTART && r[3] == MR_ATU;
  atuPedidoAuto = r[6] == RTC_ATU_AUTO;
  atuTrocaVar = !ESTAVEL && r[6] == RTC_ATU_VAR_E;   // 0.8.0
  if (atuTrocaVar) atuAlvoEst = true;
  r[6] = 0;
  atuUltimaT = r[5];
  r[3] = MR_NENHUM;                        // vale só para esta partida
  ESP.rtcUserMemoryWrite(RTC_OFS, r, sizeof r);
}

static void rtcGravar(uint8_t i, uint32_t v) {   // 0.7.2
  uint32_t r[RTC_N];
  ESP.rtcUserMemoryRead(RTC_OFS, r, sizeof r);
  r[i] = v;
  ESP.rtcUserMemoryWrite(RTC_OFS, r, sizeof r);
}

static void reiniciarPor(MotivoReinicio m) {
  uint32_t r[RTC_N];
  ESP.rtcUserMemoryRead(RTC_OFS, r, sizeof r);
  if (m == MR_VIGIA) r[2]++;
  r[3] = m;
  ESP.rtcUserMemoryWrite(RTC_OFS, r, sizeof r);
  delay(100);
  ESP.restart();
}

// Vigia: com o Wi-Fi conectado e sem nenhuma confirmação da Binance (cotação, vela ou resposta à
// sonda) por 30 min, reinicia. Defesa contra estados travados que só um reinício resolve; queda
// de Wi-Fi não conta (para isso existe a rede de configuração).
#define VIGIA_MS (30UL * 60000UL)
static uint32_t vigiaRefMs = 0;
static void vigia() {
  uint32_t agora = millis();
  if (WiFi.status() != WL_CONNECTED || modoAP || wifiTestando) { vigiaRefMs = agora; return; }
  uint32_t ref = vigiaRefMs;
  // 0.8.6: compara idades, não instantes: com a referência parada (Wi-Fi sem cair), a diferença com sinal
  // estourava aos 24,8 dias e a vigia reiniciava o relógio com as cotações chegando
  if (temDado && agora - ultimoOkMs < agora - ref) ref = ultimoOkMs;
  if (agora - ref > VIGIA_MS) {
    registrar("vigia: 30 min sem dados da Binance com Wi-Fi; reiniciando");
    reiniciarPor(MR_VIGIA);
  }
}

// ---------------------------------------------------------------------------
// CPU: 80 ou 160 MHz (configuração). O firmware é compilado para 80 MHz e o core chama
// preloop_update_frequency() a cada volta do loop, voltando a CPU à frequência compilada: por isso
// o teste da 0.4.5 não funcionou. Esta versão substitui a função do core (é "weak") e aplica a
// frequência escolhida. O core 3.1.2 aguenta a troca em funcionamento: o PWM da luz de fundo lê o
// modo turbo a cada interrupção e o os_delay_us segue a frequência do SDK; SPI, UART e Wi-Fi usam o
// relógio de 80 MHz do barramento. Partida sempre a 80 MHz até ler a configuração.
// ---------------------------------------------------------------------------
extern "C" void ets_update_cpu_frequency(uint32_t mhz);
extern "C" void preloop_update_frequency() {
  static uint8_t aplicada = 0;               // 0 = ainda não aplicada (1ª volta: acerta o SDK como o core)
  if (aplicada == cpuMhz && (((CPU2X & 1) != 0) == (cpuMhz == 160))) return;
  system_update_cpu_freq(cpuMhz == 160 ? SYS_CPU_160MHZ : SYS_CPU_80MHZ);
  if (cpuMhz == 160) CPU2X |= 1UL; else CPU2X &= ~1UL;
  ets_update_cpu_frequency(cpuMhz);
  aplicada = cpuMhz;
}

// Frequência medida: ciclos da CPU durante 1 ms do temporizador do sistema (independe da CPU)
static uint16_t cpuMedidaMhz() {
  uint32_t t0 = system_get_time(), c0 = ESP.getCycleCount(), t1;
  do { t1 = system_get_time(); } while (t1 - t0 < 1000);
  uint32_t c1 = ESP.getCycleCount();
  return (uint16_t)(((c1 - c0) + (t1 - t0) / 2) / (t1 - t0));
}

// ---------------------------------------------------------------------------
// Tela: inicialização e luz de fundo
// ---------------------------------------------------------------------------
// 0.4.8 (Leon): com a CPU a 160 MHz o brilho fica limitado a 50% (menos calor dentro do relógio).
// O valor escolhido é guardado; vale inteiro de novo ao voltar a 80 MHz.
#define BRILHO_MAX_160 50
static uint8_t brilhoEfetivo() { return cpuMhz == 160 && brilho > BRILHO_MAX_160 ? BRILHO_MAX_160 : brilho; }
static void aplicarBrilho(int b) {           // 1..100; 100 = luz de fundo no máximo
  if (b < 1) b = 1;
  if (b > 100) b = 100;
  brilho = (uint8_t)b;
  analogWrite(PINO_LUZ, 1023 - (1023 * brilhoEfetivo()) / 100);
}

// 0.7.8: driver próprio (lcd.h): reset e só a tabela do firmware original (LCMCTRL com XBGR, MADCTL 0x00)
static void iniciarTela() {
  lcd::iniciar(INIT_ORIGINAL);
  lcd::preencher(0, 0, 240, 240, 0);
}

// ---------------------------------------------------------------------------
// Tela Principal (tela.cpp)
// ---------------------------------------------------------------------------
struct SaidaTFT : Saida {
  void inicio(int x0, int y0, int w, int h) override { lcd::csBaixo(); lcd::janela(x0, y0, w, h); }
  void linha(const uint16_t* px, int w) override { lcd::pixels(px, w); }
  void fim() override { lcd::csAlto(); }
};
static SaidaTFT saidaTFT;

// Telas de sistema (tela.cpp): partida e sem Wi-Fi
static void telaConectando(const char* ssid) {
  char l[64];
  if (ssid && ssid[0]) snprintf_P(l, sizeof l, PSTR("Conectando a %s"), ssid);
  else snprintf_P(l, sizeof l, PSTR("Iniciando..."));
  partidaDesenhar(saidaTFT, l, FW_VERSAO);
}
static ChavesPrincipal chavesTela;

static void estadoAtual(EstadoPrincipal& e) {
  const ParCot& pc = parCot[slotPrincipal()];   // 0.7.7: o par da Principal na tela agora
  const InfoPar& ip = pc.info;
  const double preco = pc.preco, aberturaDia = pc.ab.v;
  const bool temDado = pc.temDado;
  e.par = ip.rotulo; e.prefixo = ip.prefixo; e.inicial = ip.inicial; e.casas = casasPreco(preco);
  e.temDado = temDado;
  e.preco = preco;
  e.variacao = pc.var24;
  e.rotuloVar = nullptr;
  if (varDia && aberturaDia > 0 && aberturaDiaT && temDado) {   // 0.6.5: só a do dia em curso
    time_t t = time(nullptr);
    if (t > 1700000000 && meiaNoiteLocal((uint32_t)t, FUSO_S) == aberturaDiaT) {
      static char r[24];
      time_t d = aberturaDiaT; struct tm lt; localtime_r(&d, &lt);
      snprintf_P(r, sizeof r, PSTR("VARIAÇÃO %02d/%02d"), lt.tm_mday, lt.tm_mon + 1);
      e.rotuloVar = r;
      e.variacao = (preco / aberturaDia - 1.0) * 100.0;
    }
  }
  uint32_t idade = temDado ? (millis() - ultimoOkMs) / 1000 : 0;
  e.atrasado = temDado && idade > LIMITE_ATRASO_S;
  e.minutosAtraso = (uint16_t)(idade / 60);
  time_t t = time(nullptr);
  e.temHora = ntpOk && t > 1700000000;
  if (e.temHora) localtime_r(&t, &e.quando);
}

static void atualizarPrincipal(bool tudo) {
  EstadoPrincipal e;
  estadoAtual(e);
  ChavesPrincipal k;
  principalChaves(e, k);
  uint8_t reg = 0;
  if (tudo) reg = REG_TUDO;
  else {
    if (strcmp(k.painel, chavesTela.painel)) reg |= REG_PAINEL;
    if (strcmp(k.preco, chavesTela.preco))   reg |= REG_PRECO;
    if (strcmp(k.rodape, chavesTela.rodape)) reg |= REG_RODAPE;
  }
  if (!reg) return;
  uint32_t t0 = micros();
  principalDesenhar(saidaTFT, e, reg);
  desenhoUs = micros() - t0;
  memVolta |= MV_TELA;                    // 0.6.5: contexto da volta mais longa
  stDesenho.add((int32_t)desenhoUs);
  chavesTela = k;
}

static void estadoGrafico(EstadoGrafico& g) {
  const Grafico& gr = graf[grafAtivo < nGraf ? grafAtivo : 0];
  const Periodo pr = PER(gr.per);
  g.velas = gr.v;
  g.n = gr.n;
  g.nMax = pr.n;
  g.intervaloS = pr.seg;
  static char rot[sizeof pr.rotulo];      // 0.7.7: a tabela está na flash; o rótulo fica numa cópia
  memcpy(rot, pr.rotulo, sizeof rot);
  g.rotulo = rot;
  const ParCot& pc = parCot[slotGraf(grafAtivo < nGraf ? grafAtivo : 0)];   // 0.7.6: o par do gráfico
  g.temDado = pc.temDado;
  g.preco = pc.preco;
  g.par = strcmp(pc.info.rotulo, "BTC/BRL") ? pc.info.rotulo : nullptr;   // BTC/BRL: sem nome no rótulo (como antes)
  g.prefixo = pc.info.prefixo; g.inicial = pc.info.inicial;
  g.casas = casasPreco(pc.temDado ? pc.preco : (gr.n ? gr.v[gr.n - 1].c : 0));
  uint32_t idade = temDado ? (millis() - ultimoOkMs) / 1000 : 0;
  g.atrasado = temDado && idade > LIMITE_ATRASO_S;
  g.minutosAtraso = (uint16_t)(idade / 60);
  g.fusoS = FUSO_S;
}

static void atualizarGrafico(bool tudo) {
  EstadoGrafico g;
  estadoGrafico(g);
  char k[96];
  graficoChave(g, k, sizeof k);
  if (!tudo && !strcmp(k, chaveGrafico)) return;
  uint32_t t0 = micros();
  graficoDesenhar(saidaTFT, g);
  desenhoUs = micros() - t0;
  memVolta |= MV_TELA;                    // 0.6.5: contexto da volta mais longa
  stDesenho.add((int32_t)desenhoUs);
  strlcpy(chaveGrafico, k, sizeof chaveGrafico);
}

// 0.6.5: sequência P, G1, G2, G3 (ou P, G1, P, G2, P, G3 com a Principal intercalada); os gráficos
// sempre do menor período para o maior. Uma duração para a Principal e uma para cada gráfico.
static void aplicarPasso(uint8_t s) {
  if (s & PASSO_PRINCIPAL) { telaAtiva = T_PRINCIPAL; princAtivo = s & 0x7F; }   // 0.7.7: qual par da Principal
  else { telaAtiva = T_GRAFICO; grafAtivo = s; }
}

static uint8_t sequencia(uint8_t* seq) {   // 0.7.7
  uint8_t pg[MAX_GRAF];
  for (uint8_t g = 0; g < nGraf; g++) pg[g] = graf[g].par;
  return seqRodizio(ligaPrincipal, ligaGrafico, nPrinc, princSlot, nGraf, pg, intercalar, seq);
}

static void rodizio() {
  uint8_t seq[MAX_SEQ];
  uint8_t n = sequencia(seq);
  if (!n) return;
  if (passoRodizio >= n) {                 // recomeça (configuração mudou)
    passoRodizio = 0; aplicarPasso(seq[0]); trocaTelaMs = millis(); redesenhar = true; return;
  }
  uint8_t s = seq[passoRodizio];
  if (n == 1 || millis() - trocaTelaMs < ((s & PASSO_PRINCIPAL) ? durPrincipalS : durGraficoS) * 1000UL) return;
  passoRodizio = (uint8_t)((passoRodizio + 1) % n);
  aplicarPasso(seq[passoRodizio]);
  trocaTelaMs = millis();
  redesenhar = true;
}

// ---------------------------------------------------------------------------
// Proteção de tela: a cada protMin minutos, passa a tela inteira por todas as cores
// (arco-íris completo, branco e preto) em protS segundos, um preenchimento a cada 50 ms
// (~23 ms de SPI cada). Não bloqueia o loop; depois redesenha a tela normal.
// ---------------------------------------------------------------------------
static uint16_t corArcoIris(uint32_t i, uint32_t n) {
  uint32_t h = i * 1536 / n;               // 6 trechos de 256
  uint8_t x = (uint8_t)(h & 255), r = 0, g = 0, b = 0;
  switch (h >> 8) {
    case 0: r = 255; g = x; break;           // vermelho → amarelo
    case 1: r = 255 - x; g = 255; break;     // → verde
    case 2: g = 255; b = x; break;           // → ciano
    case 3: g = 255 - x; b = 255; break;     // → azul
    case 4: r = x; b = 255; break;           // → magenta
    default: r = 255; b = 255 - x; break;    // → vermelho
  }
  return lcd::cor565(r, g, b);
}

static void agendarProtecao() { protProximaMs = millis() + protMin * 60000UL; }

// 0.7.2: a verificação de atualização venceu? (0.8.3: 7 dias desde a última que respondeu, com a hora vinda
// da RTC ou, depois de faltar energia, da configuração salva; sem nenhuma, 10 min depois de ligar; uma que
// falhou espera 1 h)
static uint32_t agoraParede();
static bool atuDevida() {
  if (!atuLiga || WiFi.status() != WL_CONNECTED || modoAP || wifiTestando) return false;
  uint32_t t = agoraParede();
  if (!t) return false;
  if (atuFalhaMs && desde(atuFalhaMs) < ATU_REPETIR_MS) return false;
  if (!atuUltimaT || atuUltimaT > t) return millis() >= ATU_PRIMEIRA_MS;
  return t - atuUltimaT >= ATU_INTERVALO_S;
}

static void iniciarProtecao() {
  protPasso = 0;
  protPassoMs = protInicioMs = millis();
  protVezes++;
  protPiscaVisivel = -1;
  protVerif = atuDevida();                 // 0.7.2: esta passada faz a verificação (0.8.3: no máximo 1 por semana)
  if (protVerif) atuPendente = true;
}

static void passoProtecao() {
  if ((int32_t)(millis() - protPassoMs) < 0) return;
  const int16_t passos = (int16_t)(PROT_S_FIXO * 1000UL / PROT_PASSO_MS);   // 0.7.2: 10 s fixos (200 passos)
  int16_t cores = passos - 2;                  // depois: branco e preto
  bool acabou = protPasso >= passos;
  if (protVerif) {
    // 0.7.2: só volta à cotação quando a verificação acabou e a Binance confirmou depois dela (conexão
    // refeita), com limite de 30 s desde o começo da passada
    bool pronto = !atuPendente && !atuVerificando && atuFeitaMs && wsAberto && temDado &&
                  (int32_t)(ultimoOkMs - atuFeitaMs) > 0;
    acabou = (acabou && pronto) || millis() - protInicioMs >= PROT_VERIF_MAX_MS;
  }
  if (acabou) {
    protPasso = -1;
    protVerif = false; protPiscaVisivel = -1;
    trocaTelaMs += millis() - protInicioMs;   // o rodízio não perde o tempo da passada
    agendarProtecao();
    redesenhar = true;
    return;
  }
  if (protVerif) {                             // cores em volta da faixa; o texto pisca (1 s / 0,2 s)
    uint16_t cor = corArcoIris((uint32_t)protPasso % (uint32_t)cores, (uint32_t)cores);
    lcd::preencher(0, 0, 240, FAIXA_Y0, cor);
    lcd::preencher(0, FAIXA_Y1 + 1, 240, 239 - FAIXA_Y1, cor);
    int8_t vis = (millis() - protInicioMs) % PROT_PISCA_MS < PROT_PISCA_ON ? 1 : 0;
    if (vis != protPiscaVisivel) {
      faixaDesenhar(saidaTFT, FAIXA_Y0, FAIXA_Y1, vis ? "Procurando atualizações" : nullptr);
      protPiscaVisivel = vis;
    }
  } else {
    lcd::preencher(0, 0, 240, 240, protPasso < cores ? corArcoIris(protPasso, cores) : protPasso == cores ? 0xFFFF : 0x0000);
  }
  protPasso++;
  protPassoMs += PROT_PASSO_MS;
  if ((int32_t)(millis() - protPassoMs) > PROT_PASSO_MS) protPassoMs = millis();   // atrasou: não acumula
}

// Sem Wi-Fi: instruções da rede de configuração (a contagem só redesenha a faixa dela).
// Com alguém conectado à BTC-Clock: só o logo e "Relógio em configuração" (com usuário e
// senha enquanto a senha da página for a padrão).
static void telaSemWifi() {
  static int8_t ultimoModo = -1;           // 0 = instruções, 1 = em configuração
  static uint16_t ultimaProx = 0xFFFF;
  int8_t modo = WiFi.softAPgetStationNum() > 0 ? 1 : 0;
  if (modo != ultimoModo) redesenhar = true;
  if (modo == 1) {
    if (!redesenhar) return;
    logoDesenhar(saidaTFT, "Página: http://192.168.4.1", "usuário admin, senha:", senhaWeb, FW_VERSAO);
  } else {
    uint32_t passou = millis() - ultimaTentativaWifi;
    uint16_t prox = passou >= WIFI_REPETIR_MS ? 0 : (uint16_t)((WIFI_REPETIR_MS - passou + 999) / 1000);
    if (!redesenhar && prox == ultimaProx) return;
    EstadoSemWifi e = {redeTentada, AP_SSID, senhaWeb, AP_IP, FW_VERSAO, prox};
    semWifiDesenhar(saidaTFT, e, redesenhar);
    ultimaProx = prox;
  }
  redesenhar = false;
  ultimoModo = modo;
}

// 0.6.9: tela da senha (ao ligar, ou senha nova que ninguém viu)
static void telaAcesso() {
  char l1[40];
  if (WiFi.isConnected()) snprintf_P(l1, sizeof l1, PSTR("Acesse %s"), WiFi.localIP().toString().c_str());
  else strcpy_P(l1, PSTR("Acesse: conectando..."));
  acessoDesenhar(saidaTFT, l1, "Usuário: admin", senhaWeb, FW_VERSAO);
}

static void atualizarTela() {
  static uint32_t ultima = 0;
  if (modoAP) { protPasso = -1; telaSemWifi(); return; }
  if (senhaRevelar) {                      // 0.6.9: desligado antes de 10 s na partida anterior
    static uint32_t ipMostrado = 1;
    if (!senhaRevelarDesdeMs) { senhaRevelarDesdeMs = millis() | 1; redesenhar = true; }
    if (desde(senhaRevelarDesdeMs) < SENHA_REVELAR_MS) {
      uint32_t ip = WiFi.isConnected() ? (uint32_t)WiFi.localIP() : 0;
      if (redesenhar || ip != ipMostrado) {
        redesenhar = false; ipMostrado = ip;
        telaAcesso();
      }
      return;
    }
    senhaRevelar = false; redesenhar = true;
    registrar("senha: saiu da tela (1 min)");
  }
  if (senhaNaoVista && millis() - senhaTelaDesdeMs < SENHA_TELA_MS) {   // senha gerada que ninguém viu
    if (redesenhar) {
      redesenhar = false;
      telaAcesso();
    }
    return;
  }
  // 0.4.8: depois do logo, a primeira tela só aparece com dados (antes piscava a tela "aguardando")
  static bool primeiraTela = false;
  if (!primeiraTela) {
    uint8_t seq[MAX_SEQ];                  // 0.6.5: a primeira tela é a primeira do rodízio
    if (sequencia(seq)) { passoRodizio = 0; aplicarPasso(seq[0]); }
    if (telaAtiva == T_PRINCIPAL ? !parCot[slotPrincipal()].temDado : graf[grafAtivo].n == 0) {
      if (redesenhar) { redesenhar = false; partidaDesenhar(saidaTFT, "Buscando a cotação...", FW_VERSAO); }
      return;
    }
    primeiraTela = true;
    trocaTelaMs = millis();                // a primeira tela fica o tempo inteiro dela
    redesenhar = true;
  }
  if (protPasso >= 0) { passoProtecao(); return; }
  if (protLiga && (int32_t)(millis() - protProximaMs) >= 0) { iniciarProtecao(); return; }
  rodizio();
  if (redesenhar) {
    redesenhar = false;
    if (telaAtiva == T_GRAFICO) atualizarGrafico(true); else atualizarPrincipal(true);
    ultima = millis();
    return;
  }
  if (millis() - ultima < 100) return;   // confere 10×/s; só desenha o que mudou
  ultima = millis();
  if (telaAtiva == T_GRAFICO) atualizarGrafico(false); else atualizarPrincipal(false);
}

// ---------------------------------------------------------------------------
// Wi-Fi
// ---------------------------------------------------------------------------
static void copiarCampo(char* dst, size_t n, const uint8_t* src, size_t max) {
  size_t i = 0;
  for (; i < max && i < n - 1; i++) {
    uint8_t c = src[i];
    if (c == 0 || c == 0xFF) break;
    dst[i] = (char)c;
  }
  dst[i] = 0;
}

// 0.7.9: credenciais de uma origem, lidas na hora (ssid: 33 B, pass: 65 B). false = origem sem rede.
static void iniciarEstacao(const char* ssid, const char* pass);
static bool credencial(OrigemWifi o, char* ssid, char* pass) {
  ssid[0] = pass[0] = 0;
  if (o == W_CFG) {
    strlcpy(ssid, ssidCfg, 33); strlcpy(pass, passCfg, 65);
  } else if (o == W_SDK) {
    struct station_config d;
    memset(&d, 0, sizeof d);
    wifi_station_get_config_default(&d);
    copiarCampo(ssid, 33, d.ssid, sizeof d.ssid);
    copiarCampo(pass, 65, d.password, sizeof d.password);
  } else if (o == W_EEPROM) {
    uint32_t buf[24];                     // bytes 240–335 da EEPROM
    if (ESP.flashRead(EEPROM_FLASH + EEPROM_WIFI_OFS, buf, sizeof buf)) {
      const uint8_t* b = (const uint8_t*)buf;
      copiarCampo(ssid, 33, b, 32);
      copiarCampo(pass, 65, b + 32, 64);
    }
  }
  return ssid[0] != 0;
}

static void iniciarEstacao(const char* ssid, const char* pass) {
  struct station_config c;
  memset(&c, 0, sizeof c);
  strncpy((char*)c.ssid, ssid, sizeof c.ssid);
  strncpy((char*)c.password, pass, sizeof c.password);
  c.bssid_set = 0;
  c.threshold.authmode = AUTH_OPEN;       // aceita WPA2/WPA3 misto do AX3S
  wifi_station_disconnect();
  wifi_station_set_config_current(&c);    // _current: não grava na flash
  wifi_station_connect();
}

static bool conectar(const char* ssid, const char* pass, uint32_t prazoMs) {
  if (!ssid[0]) return false;
  iniciarEstacao(ssid, pass);
  uint32_t t0 = millis();
  while (millis() - t0 < prazoMs) {
    if (WiFi.status() == WL_CONNECTED) return true;
    delay(100);
  }
  return false;
}

static void ligarAP() {
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(AP_SSID, senhaWeb);
  modoAP = true;
  ultimaTentativaWifi = millis();
  redesenhar = true;
  registrar("Wi-Fi indisponível; rede de configuração %s (WPA2) em %s", AP_SSID, WiFi.softAPIP().toString().c_str());
}

static void desligarAP() {
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  modoAP = false;
  redesenhar = true;
}

static void ajustarServidoresDns(bool forcar = false);
static void iniciarWifi() {
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.hostname(HOSTNAME);
  WiFi.setAutoReconnect(true);

  hConectou = WiFi.onStationModeConnected([](const WiFiEventStationModeConnected& e) {
    registrarD("Wi-Fi associado a %s, canal %u", e.ssid.c_str(), e.channel);
  });
  hIp = WiFi.onStationModeGotIP([](const WiFiEventStationModeGotIP& e) {
    registrarD("IP %s", e.ip.toString().c_str());
    ipDesdeMs = millis() | 1;
    ajustarServidoresDns();                // 0.5.3: o DNS principal já na 1ª consulta (antes era no loop)
  });
  hCaiu = WiFi.onStationModeDisconnected([](const WiFiEventStationModeDisconnected& e) {
    static uint32_t ultimoLog = 0;
    quedasWifi++;
    esquecerDnsRede();                     // 0.7.6: o DHCP da próxima rede (ou da mesma) informa de novo
    if (millis() - ultimoLog > 30000) {   // tentativas repetidas não enchem o log
      ultimoLog = millis();
      registrarD("Wi-Fi desconectado (motivo %u)", e.reason);
    }
  });

  // Ordem: rede configurada pela web, credenciais do SDK, EEPROM do original (sem repetir a mesma).
  // Cada uma por até 15 s, com o nome na tela; se nenhuma conectar, liga a rede de configuração.
  // 0.7.9: credenciais lidas aqui, na pilha da partida (antes ficavam 196 B fixos na RAM)
  static const OrigemWifi ORDEM[3] = {W_CFG, W_SDK, W_EEPROM};
  char ss[3][33], ps[3][65];
  for (uint8_t i = 0; i < 3; i++) credencial(ORDEM[i], ss[i], ps[i]);
  origemWifi = W_NENHUMA;
  for (uint8_t i = 0; i < 3 && origemWifi == W_NENHUMA; i++) {
    bool repetida = false;
    for (uint8_t k = 0; k < i; k++) if (!strcmp(ss[k], ss[i]) && !strcmp(ps[k], ps[i])) repetida = true;
    if (!ss[i][0] || repetida) continue;
    strlcpy(redeTentada, ss[i], sizeof redeTentada);
    telaConectando(ss[i]);
    if (conectar(ss[i], ps[i], WIFI_TENTATIVA_MS)) origemWifi = ORDEM[i];
    else registrarD("Wi-Fi: %s não conectou em %lu s", ss[i], (unsigned long)(WIFI_TENTATIVA_MS / 1000));
  }
  memset(ps, 0, sizeof ps);
  if (origemWifi == W_NENHUMA) {
    semWifiDesdeMs = millis();
    ligarAP();
    return;
  }
  quedasWifi = 0;   // as tentativas da partida não contam como queda
  registrar("Wi-Fi conectado pela rede %s", origemWifi == W_CFG ? "configurada na web" :
            origemWifi == W_SDK ? "do SDK" : "da EEPROM do original");
}

static OrigemWifi origemDe(const char* ssid) {
  if (ssidCfg[0] && !strcmp(ssid, ssidCfg)) return W_CFG;
  char ss[33], ps[65];
  credencial(W_SDK, ss, ps);
  memset(ps, 0, sizeof ps);
  if (!strcmp(ssid, ss)) return W_SDK;
  return W_EEPROM;
}

static void salvarConfigP(bool registrarSucesso);

// Senha aleatória: 12 letras/dígitos sem os confundíveis (0 O 1 l i), em 3 grupos: "k7m2-x9pq-4hrt"
// (~59 bits). Gerador de hardware do ESP8266 (aleatório de fato com o rádio ligado), sem viés.
static void gerarSenha(char* out) {
  static const char ALFA[] PROGMEM = "abcdefghjkmnpqrstuvwxyz23456789";   // 31 símbolos
  uint8_t k = 0;
  for (uint8_t i = 0; i < 12; ) {
    uint8_t b = (uint8_t)(ESP.random() ^ (ESP.getCycleCount() >> 3));
    if (b >= 248) continue;                  // 248 = 8 × 31: descarta o resto (sem viés)
    out[k++] = (char)pgm_read_byte(&ALFA[b % 31]);
    if (++i % 4 == 0 && i < 12) out[k++] = '-';
  }
  out[k] = 0;
}
static uint32_t agoraParede();
static void milhar(long long v, char* out, size_t n);
static void conferirDia();

// Troca de rede pedida pela web: testa por até 25 s; salva só se conectar
static void vigiarTesteWifi() {
  if (!wifiTestando) return;
  if (WiFi.status() == WL_CONNECTED && !strcmp(WiFi.SSID().c_str(), testeSsid)) {
    wifiTestando = false;
    strlcpy(ssidCfg, testeSsid, sizeof ssidCfg);
    strlcpy(passCfg, testePass, sizeof passCfg);
    memset(testePass, 0, sizeof testePass);   // 0.8.6: a cópia não fica na RAM
    origemWifi = W_CFG;
    snprintf_P(wifiTesteResultado, sizeof wifiTesteResultado, PSTR("%s conectou e foi salva"), testeSsid);
    wifiTrocaT = agoraParede();
    wifiTesteFalhaT = 0;                   // 0.8.7: senão o status mostrava a hora de uma falha anterior
    registrar("Wi-Fi: conectado à nova rede %s", testeSsid);
    salvarConfigP(true);
    if (modoAP) desligarAP();
    return;
  }
  if (millis() - wifiTesteDesdeMs < 25000) return;
  wifiTestando = false;
  memset(testePass, 0, sizeof testePass);
  snprintf_P(wifiTesteResultado, sizeof wifiTesteResultado, PSTR("%s não conectou; mantida a anterior"), testeSsid);
  wifiTesteFalhaT = agoraParede();
  registrar("Wi-Fi: %s não conectou em 25 s; voltando à rede anterior", testeSsid);
  if (origemWifi == W_CFG && ssidCfg[0]) iniciarEstacao(ssidCfg, passCfg);
  else {
    char ss[33], ps[65];
    if (origemWifi == W_EEPROM && credencial(W_EEPROM, ss, ps)) iniciarEstacao(ss, ps);
    else { credencial(W_SDK, ss, ps); iniciarEstacao(ss, ps); }
    memset(ps, 0, sizeof ps);
  }
}

static void tentarProximaRede() {          // sem bloquear; reveza: configurada, SDK, EEPROM do original
  static uint8_t vez = 0;
  for (uint8_t k = 0; k < 3; k++) {
    vez = (vez + 1) % 3;
    char ss[33], ps[65];                   // 0.7.9: credenciais lidas na hora
    bool tem = credencial(vez == 0 ? W_CFG : vez == 1 ? W_SDK : W_EEPROM, ss, ps);
    if (tem) { strlcpy(redeTentada, ss, sizeof redeTentada); iniciarEstacao(ss, ps); }
    memset(ps, 0, sizeof ps);
    if (tem) return;
  }
}

static void vigiarWifi() {
  if (apReconfigurarEm && (int32_t)(millis() - apReconfigurarEm) >= 0) {   // senha nova na rede BTC-Clock
    apReconfigurarEm = 0;
    if (modoAP) { WiFi.softAP(AP_SSID, senhaWeb); redesenhar = true; registrar("rede %s com a senha nova", AP_SSID); }
  }
  vigiarTesteWifi();
  if (wifiTestando) return;
  bool conectado = WiFi.status() == WL_CONNECTED;
  if (conectado) {
    semWifiDesdeMs = 0;
    if (modoAP) {
      origemWifi = origemDe(WiFi.SSID().c_str());
      desligarAP();
      registrar("Wi-Fi de volta (%s); rede de configuração desligada", WiFi.SSID().c_str());
    }
    return;
  }
  if (!semWifiDesdeMs) semWifiDesdeMs = millis();
  if (!modoAP) {                           // em uso: o SDK reconecta sozinho; depois de 3 min, rede de configuração
    if (millis() - semWifiDesdeMs > WIFI_AP_APOS_MS) ligarAP();
    return;
  }
  // Com alguém conectado à rede de configuração, não tenta o Wi-Fi: trocar de canal derrubaria a pessoa
  if (WiFi.softAPgetStationNum() > 0) { ultimaTentativaWifi = millis(); return; }
  if (millis() - ultimaTentativaWifi > WIFI_REPETIR_MS) {
    ultimaTentativaWifi = millis();
    tentarProximaRede();
  }
}

// ---------------------------------------------------------------------------
// Cotação: estado comum
// ---------------------------------------------------------------------------
#define falha(f, ...) falhaP(PSTR(f), ##__VA_ARGS__)
static void falhaP(PGM_P fmt, ...) {
  static char t[sizeof ultimoErro];       // o próprio ultimoErro pode vir nos argumentos
  va_list ap; va_start(ap, fmt); vsnprintf_P(t, sizeof t, fmt, ap); va_end(ap);
  memcpy(ultimoErro, t, sizeof t);
  if (falhasSeguidas++ == 0) {            // no log só a primeira falha da sequência
    falhaDesdeMs = millis();
    registrarD("Binance: falha (%s)", ultimoErro);
  }
}

// Toda confirmação da Binance passa por aqui: mede o maior silêncio entre duas
static bool silencioPausado = false;       // 0.6.6: queda pedida pelo firmware: o silêncio até a próxima confirmação não conta
static void confirmar() {
  uint32_t agora = millis();
  if (silencioPausado) silencioPausado = false;   // 0.6.6: primeira confirmação depois de uma queda pedida
  else if (temDado && agora - ultimoOkMs > silencioMaxMs) silencioMaxMs = agora - ultimoOkMs;
  ultimoOkMs = agora;
  wsSondaMs = 0;                           // 0.7.3: só uma confirmação responde a sonda (ping não)
}

// 0.7.7: intervalo da sonda que se ajusta. Mercado parado (sonda respondida sem nenhuma cotação desde a
// anterior): sobe 10 s, até 60 s; cotações com folga: desce 2 s por cotação, até 20 s. O silêncio (30 s
// sem nenhum quadro; os pings vêm a cada ~20 s) e o prazo da resposta (10 s) não mudam.
static uint32_t wsSondaIntMs = WS_SONDA_MS, wsUltCotMs = 0;
static bool     wsCotDesdeSonda = false;
static void sondaCotacao() {
  uint32_t ag = millis();
  if (wsUltCotMs && ag - wsUltCotMs < wsSondaIntMs / 2 && wsSondaIntMs > WS_SONDA_MS)
    wsSondaIntMs = wsSondaIntMs - WS_SONDA_DESCE_MS > WS_SONDA_MS ? wsSondaIntMs - WS_SONDA_DESCE_MS : WS_SONDA_MS;
  wsUltCotMs = ag | 1;
  wsCotDesdeSonda = true;
}
static void sondaRespondida() {
  if (!wsCotDesdeSonda && wsSondaIntMs < WS_SONDA_MAX_MS)
    wsSondaIntMs = wsSondaIntMs + WS_SONDA_SOBE_MS < WS_SONDA_MAX_MS ? wsSondaIntMs + WS_SONDA_SOBE_MS : WS_SONDA_MAX_MS;
  wsCotDesdeSonda = false;
}

static void definirAbertura(uint8_t slot, double p, uint8_t origem) {   // 0.6.5: abertura do dia em curso (0.7.7: por par)
  Abertura& a = parCot[slot].ab;
  a.v = p; a.origem = origem; a.quandoT = agoraParede();
  a.precisa = false; a.espera = false;
  time_t d = aberturaDiaT; struct tm lt; localtime_r(&d, &lt);
  char n[24]; precoBR(p, casasPreco(p), n, sizeof n);
  const InfoPar& ip = parCot[slot].info;
  registrarD("abertura do dia %02d/%02d (%s): %s%s%s (%s)", lt.tm_mday, lt.tm_mon + 1, ip.rotulo, ip.prefixo, ip.prefixo[0] ? " " : "", n,
            origem == AB_STREAM ? "1ª cotação depois de 00:00" : origem == AB_VELAS ? "das velas carregadas" : "vela de 1 h das 00:00");
}

// 0.6.5: vela em curso de cada gráfico pelo preço (o stream não manda mais velas)
static void velasPorPreco(uint8_t slot, uint32_t t, float p) {
  if (!ligaGrafico) return;
  bool mudou = false;
  for (uint8_t g = 0; g < nGraf; g++)
    if (slotGraf(g) == slot) mudou |= velaPorPreco(graf[g].v, graf[g].n, PER(graf[g].per).n, PER(graf[g].per).seg, t, p);
  if (mudou) velasPeloPreco++;
}

static void novaCotacao(uint8_t slot, double ultimo, double abertura, uint32_t tE) {
  ParCot& pc = parCot[slot];               // 0.7.6: cada par tem a sua cotação (variação pela abertura, como o BTC Status)
  pc.preco = ultimo; pc.var24 = (ultimo / abertura - 1.0) * 100.0; pc.temDado = true; pc.cotacoes++;
  if (tE) {
    // 1ª cotação do dia novo, sem buraco desde antes da meia-noite (conferirDia): é a abertura do dia
    if (pc.ab.espera && aberturaDiaT && tE >= aberturaDiaT) definirAbertura(slot, ultimo, AB_STREAM);
    pc.ab.tickerT = tE;
    velasPorPreco(slot, tE, (float)ultimo);
  }
  sondaCotacao();                          // 0.7.7: intervalo da sonda pelo ritmo das cotações
  confirmar();
  temDado = true;
  if (falhasSeguidas) {
    static char dv[24];
    duracao((millis() - falhaDesdeMs) / 1000, dv, sizeof dv);
    registrarD("Binance: voltou após %s", dv);
    falhasSeguidas = 0;
  }
}

// Número decimal simples ("512345.67000000"), sem strtod: o strtod/strtof da newlib ocupa
// ~8 KB de flash e guarda blocos no heap (fragmentação). A Binance não usa expoente.
static double lerNumero(const char* p, const char** fim) {
  const char* ini = p;
  bool neg = false;
  if (*p == '-' || *p == '+') neg = *p++ == '-';
  uint64_t m = 0;
  int dig = 0, esc = 0;
  bool algum = false;
  for (; *p >= '0' && *p <= '9'; p++, algum = true) {
    if (dig < 18) { m = m * 10 + (uint64_t)(*p - '0'); if (m) dig++; } else esc++;
  }
  if (*p == '.') {
    for (p++; *p >= '0' && *p <= '9'; p++, algum = true)
      if (dig < 18) { m = m * 10 + (uint64_t)(*p - '0'); if (m) dig++; esc--; }
  }
  if (fim) *fim = algum ? p : ini;
  double v = (double)m, d = 1;
  for (int i = esc < 0 ? -esc : esc; i > 0; i--) d *= 10;
  v = esc < 0 ? v / d : v * d;
  return neg ? -v : v;
}

static bool campoNumero(const char* js, const char* nome, double& v) {
  char chave[24];
  int n = snprintf_P(chave, sizeof chave, PSTR("\"%s\":\""), nome);
  const char* p = strstr(js, chave);
  if (!p) return false;
  p += n;
  const char* fim;
  v = lerNumero(p, &fim);
  return fim != p;
}

// ---------------------------------------------------------------------------
// DNS (0.5.2): 9.9.9.9 primeiro, o do roteador se ele falhar, o último IP como reserva
// ---------------------------------------------------------------------------
static const IPAddress DNS_QUAD9(9, 9, 9, 9);
#define DNS_PRAZO_MS 1500                  // por servidor (o pedido é repetido na metade do prazo)
static IPAddress dnsPrincipal(9, 9, 9, 9); // 0.5.3: escolhido na página (padrão 9.9.9.9)
static IPAddress dnsAplicado;              // o que este firmware pôs como 1º DNS do lwIP
static IPAddress dnsRoteador;              // o que o DHCP da rede entregou (0.7.6: zerado ao cair ou trocar de rede)
static bool dnsDhcp = false;               // 0.7.6: principal = o DNS do DHCP da rede (sem DNS público)
#define DNS_CFG_DHCP 0xFFFFFFFFUL          // 0.7.6: dnsIp salvo para "DHCP da rede" (versões antigas leem Quad9)
static uint64_t dnsBytesRx = 0, dnsBytesTx = 0;   // 0.6.0: tráfego do DNS próprio (UDP, sem cabeçalhos)
static uint32_t dnsPeloPrincipal = 0, dnsPeloRoteador = 0, dnsPeloUltimoIp = 0, dnsFalhas = 0, dnsUltimoMs = 0;

// Nome dos DNS públicos conhecidos (diagnóstico); nullptr = desconhecido
static PGM_P nomeDns(const IPAddress& a) {
  uint32_t v = ((uint32_t)a[0] << 24) | ((uint32_t)a[1] << 16) | ((uint32_t)a[2] << 8) | a[3];
  switch (v) {
    case 0x09090909: case 0x95707070: return PSTR("Quad9");          // 9.9.9.9, 149.112.112.112
    case 0x01010101: case 0x01000001: return PSTR("Cloudflare");     // 1.1.1.1, 1.0.0.1
    case 0x08080808: case 0x08080404: return PSTR("Google");         // 8.8.8.8, 8.8.4.4
    case 0xD043DEDE: case 0xD043DCDC: return PSTR("OpenDNS");        // 208.67.222.222, 208.67.220.220
    case 0x5E8C0E0E: case 0x5E8C0F0F: return PSTR("AdGuard");        // 94.140.14.14, 94.140.15.15 (0.7.6)
  }
  if ((v >> 8) == 0x2D5A1C || (v >> 8) == 0x2D5A1E) return PSTR("NextDNS");   // 45.90.28.x, 45.90.30.x (0.7.6)
  return nullptr;
}

static void esquecerDnsRede() { dnsRoteador = IPAddress(); dnsAplicado = IPAddress(); }   // 0.7.6

static void textoIp(const IPAddress& a, char* b, size_t n) { snprintf_P(b, n, PSTR("%u.%u.%u.%u"), a[0], a[1], a[2], a[3]); }

// O DHCP entrega o DNS do roteador (de novo a cada renovação): guarda-o e põe o principal na frente.
// Vale para o resto do sistema (NTP), que usa o DNS do lwIP. forcar = o principal acabou de mudar.
static void ajustarServidoresDns(bool forcar) {
  if (WiFi.status() != WL_CONNECTED) return;
  IPAddress d0 = WiFi.dnsIP(0);
  ip_addr_t a;
  if (dnsDhcp) {                           // 0.7.6: o principal é o do DHCP da rede, sem reserva pública
    if (d0.isSet() && d0 != dnsAplicado) dnsRoteador = d0;
    if (!dnsRoteador.isSet()) return;
    dnsPrincipal = dnsRoteador;
    if (d0 != dnsRoteador) { ip_addr_set_ip4_u32(&a, (uint32_t)dnsRoteador); dns_setserver(0, &a); }
    dnsAplicado = dnsRoteador;
    return;
  }
  if (!forcar && d0 == dnsPrincipal) return;
  if (d0.isSet() && d0 != dnsPrincipal && d0 != dnsAplicado) dnsRoteador = d0;   // não confundir o antigo principal
  ip_addr_set_ip4_u32(&a, (uint32_t)dnsPrincipal);
  dns_setserver(0, &a);
  dnsAplicado = dnsPrincipal;
  if (dnsRoteador.isSet() && dnsRoteador != dnsPrincipal) { ip_addr_set_ip4_u32(&a, (uint32_t)dnsRoteador); dns_setserver(1, &a); }
}

// Uma consulta A a um servidor, por UDP, com prazo. Buffer de 512 B no heap só durante a consulta.
static bool consultarDns(const IPAddress& servidor, const char* host, IPAddress& ip) {
  uint8_t* b = (uint8_t*)malloc(512);
  if (!b) return false;
  bool ok = false;
  uint16_t id = (uint16_t)ESP.random();
  size_t n = dnsMontarConsulta(b, 512, id, host);
  WiFiUDP u;
  if (n && u.begin(49152 + (ESP.random() % 16000))) {
    uint32_t t0 = millis();
    bool reenviado = false;
    u.beginPacket(servidor, 53); u.write(b, n); u.endPacket(); dnsBytesTx += n;
    while (millis() - t0 < DNS_PRAZO_MS) {
      int tam = u.parsePacket();
      if (tam > 0) {
        int lido = u.read(b, 512);
        if (lido > 0) dnsBytesRx += (unsigned)lido;
        uint8_t a[4]; uint32_t ttl;
        if (lido > 0 && u.remoteIP() == servidor && dnsLerResposta(b, (size_t)lido, id, a, &ttl)) {
          ip = IPAddress(a[0], a[1], a[2], a[3]);
          ok = true;
          break;
        }
      }
      if (!reenviado && millis() - t0 > DNS_PRAZO_MS / 2) {   // UDP pode perder o pacote
        reenviado = true;
        n = dnsMontarConsulta(b, 512, id, host);
        u.beginPacket(servidor, 53); u.write(b, n); u.endPacket(); dnsBytesTx += n;
      }
      if (TlsEnxuto::aoEsperar) TlsEnxuto::aoEsperar();   // 0.7.2
      delay(5);
    }
    u.stop();
  }
  free(b);
  return ok;
}

static bool resolverHost(const char* host, IPAddress& ip) {
  uint32_t t0 = millis();
  char pr[16]; textoIp(dnsPrincipal, pr, sizeof pr);
  if (consultarDns(dnsPrincipal, host, ip)) {
    dnsPeloPrincipal++;
  } else if (dnsRoteador.isSet() && dnsRoteador != dnsPrincipal && consultarDns(dnsRoteador, host, ip)) {
    dnsPeloRoteador++;
    registrarD("DNS: %s pelo DHCP da rede (%s não respondeu)", host, pr);
  } else if (ipHost[indiceHost(host)]) {
    ip = IPAddress(ipHost[indiceHost(host)]);
    dnsPeloUltimoIp++;
    char t[16]; snprintf_P(t, sizeof t, PSTR("%u.%u.%u.%u"), ip[0], ip[1], ip[2], ip[3]);
    registrarD("DNS: %s sem resposta; usando o último IP (%s)", host, t);
  } else {
    dnsFalhas++;
    dnsUltimoMs = millis() - t0;
    stDns.add((int32_t)dnsUltimoMs);
    snprintf_P(ultimoErro, sizeof ultimoErro, PSTR("DNS: %s sem resposta (%s e DHCP da rede)"), host, pr);
    return false;
  }
  dnsUltimoMs = millis() - t0;
  stDns.add((int32_t)dnsUltimoMs);
  return true;
}

// ---------------------------------------------------------------------------
// TLS (uma conexão por vez)
// ---------------------------------------------------------------------------
static void notarRegistros() {             // maior registro recebido (diagnóstico)
  if (tls.maiorRegistro() > regMaiorVisto) { regMaiorVisto = tls.maiorRegistro(); regMaiorHost = tlsHost; }
}

// Menor nível em que cabe um registro de "reg" bytes (registro + 5 <= buffer + 325)
static uint8_t nivelPara(uint16_t reg) {
  for (uint8_t i = 0; i < N_NIVEIS; i++) if ((uint32_t)reg + 5 <= (uint32_t)TAM_RX[i] + 325) return i;
  return N_NIVEIS - 1;
}

// Registro recusado (erro 6): sobe o endereço direto para o nível em que ele cabe. false = já no máximo.
static bool subirNivel(uint8_t& nivel, uint16_t reg, const char* quando) {
  uint8_t n = reg ? nivelPara(reg) : (uint8_t)(nivel + 1);
  if (n <= nivel) n = nivel + 1;
  if (n >= N_NIVEIS) return false;
  registrarD("TLS: %s (%s) mandou registro de %u B (não cabe em %u KB); %s com %u KB", tlsHost, ipTls, reg,
            TAM_RX[nivel] / 1024, quando, TAM_RX[n] / 1024);
  nivel = n;
  return true;
}

static bool tlsAtu = false;                // 0.7.2: conexão da verificação de atualização
static uint32_t atuHandshakeMs = 0;

static bool abrirTls(const char* host, uint16_t porta) {
  tls.stop();
  IPAddress ip;
  if (!resolverHost(host, ip)) return false;
  tlsHost = host;
  snprintf_P(ipTls, sizeof ipTls, PSTR("%u.%u.%u.%u"), ip[0], ip[1], ip[2], ip[3]);
  uint8_t& nivel = nivelDe(host);
  bool subiu = false;
  for (int tentativa = 0; tentativa < 3; tentativa++) {
    // 0.4.8: 16 KB só com heap de sobra (na 0.4.7 o heap mínimo caiu a 5,9 KB com 16 KB)
    if (TAM_RX[nivel] == 16384 && ESP.getFreeHeap() < 16384UL + 325UL + 13312UL) {
      snprintf_P(ultimoErro, sizeof ultimoErro, PSTR("TLS %s: sem heap para 16 KB (%lu livres)"), host, (unsigned long)ESP.getFreeHeap());
      registrarD("TLS: %s precisa de 16 KB, mas há só %lu B de heap; não tentado", host, (unsigned long)ESP.getFreeHeap());
      nivel = 2;
      return false;
    }
    rxTls = TAM_RX[nivel];
    tls.setBufferSizes(rxTls, 512);
    tls.setTimeout(PRAZO_REDE_MS);
    heapAntesTls = ESP.getFreeHeap();
    uint32_t t0 = millis();
    if (tls.connect(ip, porta, host)) {
      uint32_t hs = millis() - t0;
      bool ehWs = false;
      for (const auto& sv : SERVIDORES_WS) if (sv.host == host) ehWs = true;
      if (tlsAtu) atuHandshakeMs = hs;     // 0.7.2: GitHub fora das estatísticas da Binance
      else if (ehWs) { handshakeMs = hs; stHandshake.add((int32_t)hs); }
      else { handshakeHistMs = hs; stHandshakeHist.add((int32_t)hs); }
      ipHost[indiceHost(host)] = (uint32_t)ip;   // reserva do DNS
      heapComTls = ESP.getFreeHeap();
      blocoComTls = ESP.getMaxFreeBlockSize();
      conexoesTls++;
      notarRegistros();
      if (subiu) registrarD("TLS: %s conectou com %u KB", host, rxTls / 1024);
      return true;
    }
    uint32_t dur = millis() - t0;
    char e[32];
    int cod = tls.getLastSSLError(e, sizeof e);
    snprintf_P(ultimoErro, sizeof ultimoErro, PSTR("TLS %s (%s):%u erro %d (%s) %u KB %lu ms heap %lu"),
               host, ipTls, porta, cod, e, rxTls / 1024, (unsigned long)dur, (unsigned long)ESP.getFreeHeap());
    tls.stop();
    if (cod == TLS_ERR_GRANDE && subirNivel(nivel, tls.registroRecusado(), "tentando de novo")) {
      subiu = true;
      continue;
    }
    if (nivel == 3) {                      // nem com 16 KB: a próxima tentativa volta a 8 KB
      nivel = 2;
      registrarD("TLS: %s falhou com 16 KB; a próxima tentativa usa 8 KB", host);
    }
    return false;
  }
  return false;
}

static void quedaDeBlocoGrande() {        // conexão caiu: se foi registro grande demais, este endereço sobe de nível
  notarRegistros();
  if (tls.getLastSSLError() == TLS_ERR_GRANDE && tlsHost[0]) subirNivel(nivelDe(tlsHost), tls.registroRecusado(), "próxima conexão");
}

static int lerLinha(char* buf, size_t n, uint32_t prazo) {
  size_t i = 0;
  while ((int32_t)(prazo - millis()) > 0) {
    int c = tls.read();
    if (c < 0) {
      if (!tls.connected()) return -1;
      if (TlsEnxuto::aoEsperar) TlsEnxuto::aoEsperar();   // 0.7.2
      delay(1);
      continue;
    }
    if (c == '\n') {
      if (i && buf[i - 1] == '\r') i--;
      buf[i] = 0;
      return (int)i;
    }
    if (i + 1 < n) buf[i++] = (char)c;
  }
  return -1;
}

static bool lerBytes(char* dst, size_t n, uint32_t prazo) {
  size_t i = 0;
  while (i < n) {
    if ((int32_t)(prazo - millis()) <= 0) return false;
    int k = tls.read((uint8_t*)dst + i, n - i);
    if (k > 0) { i += (size_t)k; continue; }
    if (!tls.connected() && !tls.available()) return false;
    if (TlsEnxuto::aoEsperar) TlsEnxuto::aoEsperar();     // 0.7.2
    delay(1);
  }
  return true;
}

// ---------------------------------------------------------------------------
// HTTP: histórico das velas, abertura do dia e cotação inicial
// ---------------------------------------------------------------------------
typedef bool (*AoCorpo)(const char* p, size_t n, void* ctx);   // false = parar (erro)

// 0.7.8: "HTTP/1.1 200 OK" → 200 (-1 se não for linha de status); no lugar do sscanf (~2 KB de biblioteca)
static int statusHttp(const char* l) {
  if (strncmp_P(l, PSTR("HTTP/"), 5)) return -1;
  l = strchr(l, ' ');
  if (!l) return -1;
  int v = 0, n = 0;
  for (++l; *l >= '0' && *l <= '9' && n < 3; l++, n++) v = v * 10 + (*l - '0');
  return n == 3 ? v : -1;
}

// GET no REST da Binance, corpo entregue em pedaços (chunked ou Content-Length).
static bool httpGet(const char* host, const char* caminho, AoCorpo aoCorpo, void* ctx, bool manter, const char* nome) {
  uint32_t prazo = millis() + PRAZO_REDE_MS;
  static char lin[96];
  int status = 0;
  long tamanho = -1;
  bool chunked = false, fechar = false, ok = false;

  if (!tls.connected()) {
    if (!abrirTls(host, 443)) { falha("%s: %s", nome, ultimoErro); return false; }
  }
  {
    int n = snprintf_P(trabalho, sizeof trabalho, PSTR("GET %s HTTP/1.1\r\nHost: %s\r\nUser-Agent: BTC-Clock\r\n"
                     "Accept: application/json\r\nConnection: keep-alive\r\n\r\n"), caminho, host);
    if (tls.write((const uint8_t*)trabalho, n) != (size_t)n) { falha("%s: envio", nome); goto fim; }
  }
  if (lerLinha(lin, sizeof lin, prazo) < 0) {   // (o nível sobe em fim:)
    char e[32]; int cod = tls.getLastSSLError(e, sizeof e);
    falha("%s: sem resposta de %s (TLS %d, %s, %u KB, registro %u B)", nome, ipTls, cod, tls.connected() ? "aberta" : "fechada",
          rxTls / 1024, tls.registroRecusado());
    goto fim;
  }
  if ((status = statusHttp(lin)) < 0) { falha("%s: resposta inválida", nome); goto fim; }
  while (true) {
    int n = lerLinha(lin, sizeof lin, prazo);
    if (n < 0) { falha("%s: cabeçalho incompleto", nome); goto fim; }
    if (n == 0) break;
    if (!strncasecmp_P(lin, PSTR("content-length:"), 15)) tamanho = atol(lin + 15);
    else if (!strncasecmp_P(lin, PSTR("transfer-encoding:"), 18) && strcasestr(lin, "chunked")) chunked = true;
    else if (!strncasecmp_P(lin, PSTR("connection:"), 11) && strcasestr(lin, "close")) fechar = true;
  }
  if (status != 200) {
    falha("%s: HTTP %d", nome, status);
    fechar = true;
    goto fim;
  }
  {
    static char pedaco[128];
    if (chunked) {
      while (true) {
        if (lerLinha(lin, sizeof lin, prazo) < 0) { falha("%s: bloco incompleto", nome); goto fim; }
        unsigned long n = strtoul(lin, nullptr, 16);
        if (n == 0) { lerLinha(lin, sizeof lin, prazo); break; }
        while (n) {
          size_t k = n > sizeof pedaco ? sizeof pedaco : n;
          if (!lerBytes(pedaco, k, prazo)) { falha("%s: corpo incompleto", nome); goto fim; }
          if (!aoCorpo(pedaco, k, ctx)) { fechar = true; goto fim; }
          n -= k;
        }
        lerLinha(lin, sizeof lin, prazo);   // CRLF depois do bloco
      }
    } else if (tamanho >= 0) {
      while (tamanho > 0) {
        size_t k = (size_t)tamanho > sizeof pedaco ? sizeof pedaco : (size_t)tamanho;
        if (!lerBytes(pedaco, k, prazo)) { falha("%s: corpo incompleto", nome); goto fim; }
        if (!aoCorpo(pedaco, k, ctx)) { fechar = true; goto fim; }
        tamanho -= k;
      }
    } else {
      falha("%s: resposta sem tamanho", nome);
      goto fim;
    }
  }
  ok = true;
fim:
  if (!ok) quedaDeBlocoGrande();           // bloco grande no meio do corpo: o endereço sobe de nível
  if (!ok || !manter || fechar) tls.stop();
  return ok;
}

// --- histórico das velas: [[abertura(ms),"o","h","l","c",...],...] lido em fluxo ---
// Agrupamento de velas da Binance (base) em velas maiores (seg). Serve ao histórico e ao stream:
// o stream reenvia a vela base em curso a cada ~2 s, então a vela agrupada guarda a máxima e a
// mínima das bases já fechadas (prefH/prefL) e soma só a base em curso por cima.
static void acumular(Vela* v, uint8_t& n, uint8_t max, uint32_t seg, Acumulo& a, const Vela& b) {
  uint32_t t = b.t - b.t % seg;
  if (n && t == v[n - 1].t) {
    Vela& u = v[n - 1];
    if (b.t != a.baseT) {
      if (b.t < a.baseT) return;          // base antiga atrasada
      a.prefH = u.h; a.prefL = u.l; a.baseT = b.t;   // a base anterior fechou
    }
    u.h = b.h > a.prefH ? b.h : a.prefH;
    u.l = b.l < a.prefL ? b.l : a.prefL;
    u.c = b.c;
    return;
  }
  if (n && t < v[n - 1].t) return;       // antiga (troca de período em curso)
  if (n >= max) { memmove(v, v + 1, sizeof(Vela) * (max - 1)); n = max - 1; }
  v[n++] = {t, b.o, b.h, b.l, b.c};
  a.baseT = b.t; a.prefH = 0; a.prefL = 3.4e38f;
}

struct LeitorVelas { uint8_t prof, campo, nTok; char tok[24]; Vela atual; Vela* destino; uint8_t n, max;
                     uint32_t seg; Acumulo acum; uint16_t nBase; uint32_t ultimaBaseT; };

static void fecharCampo(LeitorVelas& L) {
  L.tok[L.nTok] = 0;
  if (L.nTok) {
    switch (L.campo) {
      case 0: L.atual.t = (uint32_t)(lerNumero(L.tok, nullptr) / 1000); break;
      case 1: L.atual.o = (float)lerNumero(L.tok, nullptr); break;
      case 2: L.atual.h = (float)lerNumero(L.tok, nullptr); break;
      case 3: L.atual.l = (float)lerNumero(L.tok, nullptr); break;
      case 4: L.atual.c = (float)lerNumero(L.tok, nullptr); break;
    }
  }
  L.nTok = 0;
}

static bool aoCorpoVelas(const char* p, size_t n, void* ctx) {
  LeitorVelas& L = *(LeitorVelas*)ctx;
  for (size_t i = 0; i < n; i++) {
    char c = p[i];
    if (c == '[') {
      if (++L.prof == 2) { L.campo = 0; L.nTok = 0; memset(&L.atual, 0, sizeof L.atual); }
    } else if (c == ']') {
      if (L.prof == 2) {
        fecharCampo(L);
        if (L.campo >= 4 && L.atual.t && L.atual.o > 0) {
          acumular(L.destino, L.n, L.max, L.seg, L.acum, L.atual);
          L.nBase++;
          L.ultimaBaseT = L.atual.t;
        }
      }
      if (L.prof) L.prof--;
    } else if (c == ',') {
      if (L.prof == 2) { fecharCampo(L); L.campo++; }
    } else if (L.prof == 2 && L.campo <= 4 && c != '"' && c != ' ' && L.nTok + 1 < sizeof L.tok) {
      L.tok[L.nTok++] = c;
    }
  }
  return true;
}

// Histórico em páginas de até HIST_LOTE velas na mesma conexão: cada resposta fica em ~3 KB,
// então nenhum bloco TLS passa do buffer pequeno. (0.4.0: 75 velas de uma vez, ~11 KB, podiam
// vir num bloco maior que 8 KB; o erro fazia todas as conexões passarem a 16 KB e falharem.)
// Segue até uma página vir incompleta (chegou à vela em curso); o acúmulo guarda só as pr.n
// mais recentes. Sem hora (NTP), um pedido só. "pedir" faz o GET e alimenta L (testável no PC).
#define HIST_LOTE 16          // 0.5.0: 16 velas ~3,6 KB, abaixo do handshake (3,8 KB): tudo no buffer de 4 KB
typedef bool (*PedirVelas)(const char* caminho, LeitorVelas& L);
static bool historicoPaginado(const char* sim, const char* intervalo, uint32_t baseS, uint16_t total, uint32_t agora, bool comHora,
                              LeitorVelas& L, PedirVelas pedir) {
  uint32_t inicio = comHora ? (agora / baseS - (total - 1)) * baseS : 0;
  uint8_t paginas = (total + HIST_LOTE - 1) / HIST_LOTE + 2;   // limite de segurança
  for (uint8_t pg = 0; pg < paginas; pg++) {
    uint16_t lote = comHora ? HIST_LOTE : total;
    static char caminho[112];
    if (comHora) snprintf_P(caminho, sizeof caminho, PSTR("/api/v3/klines?symbol=%s&interval=%s&startTime=%lu000&limit=%u"),
                            sim, intervalo, (unsigned long)inicio, lote);
    else snprintf_P(caminho, sizeof caminho, PSTR("/api/v3/klines?symbol=%s&interval=%s&limit=%u"), sim, intervalo, lote);
    L.prof = L.campo = L.nTok = 0;
    L.nBase = 0;
    if (!pedir(caminho, L)) return false;
    if (!comHora || L.nBase < lote) return true;   // página incompleta: chegou à vela em curso
    inicio = L.ultimaBaseT + baseS;
  }
  return true;
}

static const char* hostHistAtual = "";
static bool pedirVelasHttp(const char* caminho, LeitorVelas& L) {
  lotePedidosAgora++;                      // 0.6.5: pedidos do lote (Diagnóstico)
  return httpGet(hostHistAtual, caminho, aoCorpoVelas, &L, true, "histórico");
}

// 0.6.5: um gráfico (posição g) pelo endereço atual; mesmo incompleto, o que chegou vale (em ordem)
static bool buscarGrafico(uint8_t g, uint32_t agora) {
  const Periodo pr = PER(graf[g].per);
  static LeitorVelas L;                    // estático: não pesa na pilha
  memset(&L, 0, sizeof L);
  L.destino = graf[g].v; L.max = pr.n; L.seg = pr.seg;
  const uint16_t total = (uint16_t)pr.n * pr.mult + pr.mult - 1;   // mult - 1 a mais: 1ª agrupada incompleta
  bool ok = historicoPaginado(parSim[slotGraf(g)], pr.intervalo, pr.seg / pr.mult, total, agora, agora > 1700000000, L, pedirVelasHttp);
  if (L.n) { graf[g].n = L.n; chaveGrafico[0] = 0; }
  if (ok && !L.n) { falha("histórico: resposta sem velas"); ok = false; }
  if (ok) { graf[g].precisa = false; loteGraficos++; loteVelas += L.n; }
  return ok;
}

// 0.6.5: abertura do dia pelas velas já carregadas (vela de até 1 h que começa na meia-noite local)
static bool aberturaPelasVelas(uint8_t slot) {
  if (!aberturaDiaT) return false;
  for (uint8_t g = 0; g < nGraf; g++) {
    if (PER(graf[g].per).seg > 3600 || graf[g].precisa || slotGraf(g) != slot) continue;
    for (uint8_t i = 0; i < graf[g].n; i++)
      if (graf[g].v[i].t == aberturaDiaT && graf[g].v[i].o > 0) { definirAbertura(slot, graf[g].v[i].o, AB_VELAS); return true; }
  }
  return false;
}

// 0.7.7: algum par da Principal precisa buscar a abertura (só com a variação no dia ligada)
static int8_t aberturaPendente() {
  if (!varDia) return -1;
  for (uint8_t i = 0; i < nPrinc; i++) if (parCot[princSlot[i]].ab.precisa) return (int8_t)princSlot[i];
  return -1;
}
// 0.7.7: tenta pelas velas os pares que precisam; devolve true se nenhum ficou precisando
static bool aberturasPelasVelas() {
  bool falta = false;
  for (uint8_t i = 0; i < nPrinc; i++) {
    Abertura& a = parCot[princSlot[i]].ab;
    if (a.precisa && !aberturaPelasVelas(princSlot[i])) falta = true;
  }
  return !falta;
}
// Pede a abertura de um par da Principal (velas carregadas antes; senão, a busca no próximo lote)
static void pedirAbertura(uint8_t slot) {
  Abertura& a = parCot[slot].ab;
  if (!varDia || !aberturaDiaT || a.v > 0 || a.espera) return;
  if (aberturaPelasVelas(slot)) return;
  a.precisa = true; histFalhasSeguidas = 0; proximoHistMs = millis();
}

// 0.6.5: vela de 1 h das 00:00 locais (o "o" dela é a abertura do dia), na conexão do histórico
static bool buscarAbertura(uint8_t slot) {
  static LeitorVelas L;
  static Vela v[1];
  memset(&L, 0, sizeof L);
  L.destino = v; L.max = 1; L.seg = 3600;
  static char caminho[96];
  snprintf_P(caminho, sizeof caminho, PSTR("/api/v3/klines?symbol=%s&interval=1h&startTime=%lu000&limit=1"),
             parSim[slot], (unsigned long)aberturaDiaT);
  aberturaPedidos++;
  loteAbertura = true;
  if (!pedirVelasHttp(caminho, L)) { aberturaFalhas++; return false; }
  if (!L.n || v[0].t != aberturaDiaT || v[0].o <= 0) { aberturaFalhas++; falha("abertura do dia: sem a vela das 00:00"); return false; }
  definirAbertura(slot, v[0].o, AB_HISTORICO);
  return true;
}

// 0.7.7: cotação inicial de um par (o miniTicker só manda quando o preço muda: um par parado ficava
// "aguardando" até a 1ª negociação). /api/v3/ticker/24hr com type=MINI: ~300 B, na conexão do histórico.
// Uma tentativa por par posto em uso; falha não conta (o stream traz o preço quando mudar).
static int8_t cotacaoInicialPendente() {
  uint8_t uso = paresEmUso();
  for (uint8_t i = 0; i < MAX_PARES; i++)
    if ((uso & (1u << i)) && !parCot[i].temDado && !parCot[i].inicialFeita) return (int8_t)i;
  return -1;
}
struct LeitorTicker { char b[200]; uint16_t n; };
static bool aoCorpoTicker(const char* p, size_t n, void* ctx) {
  LeitorTicker& L = *(LeitorTicker*)ctx;
  size_t k = n < sizeof L.b - 1 - L.n ? n : sizeof L.b - 1 - L.n;   // "openPrice" e "lastPrice" vêm no começo
  memcpy(L.b + L.n, p, k); L.n += (uint16_t)k; L.b[L.n] = 0;
  return true;
}
static void buscarCotacaoInicial(uint8_t slot) {
  ParCot& pc = parCot[slot];
  pc.inicialFeita = true;
  static LeitorTicker L;
  L.n = 0; L.b[0] = 0;
  static char caminho[64];
  snprintf_P(caminho, sizeof caminho, PSTR("/api/v3/ticker/24hr?symbol=%s&type=MINI"), parSim[slot]);
  lotePedidosAgora++;
  uint32_t fs = falhasSeguidas;
  bool ok = httpGet(hostHistAtual, caminho, aoCorpoTicker, &L, true, "cotação inicial");
  double c = 0, o = 0;
  if (ok && campoNumero(L.b, "lastPrice", c) && campoNumero(L.b, "openPrice", o) && c > 0 && o > 0) {
    if (!pc.temDado) { pc.preco = c; pc.var24 = (c / o - 1.0) * 100.0; pc.temDado = true; temDado = true; }
    registrarD("cotação inicial de %s pelo REST", pc.info.rotulo);
  } else {
    falhasSeguidas = fs;                   // não é falha da Binance: o stream traz o preço quando mudar
    registrarD("cotação inicial de %s: sem resposta (espera o stream)", pc.info.rotulo);
  }
}

// Gráficos com a mesma vela da Binance de um que já tem velas: copia (sem pedido; ex.: 4 h do 6 h)
// 0.7.6: chave da vela da Binance de cada gráfico: intervalo e par ("15m#0"); só copia do mesmo par
static void chavesVelas(const char** iv, uint8_t* nv) {
  static char k[MAX_GRAF][8];
  for (uint8_t g = 0; g < nGraf; g++) {
    snprintf_P(k[g], sizeof k[g], PSTR("%s#%u"), PER(graf[g].per).intervalo, slotGraf(g));
    iv[g] = k[g]; nv[g] = PER(graf[g].per).n;
  }
}

static void copiarDasFontes() {
  const char* iv[MAX_GRAF]; uint8_t nv[MAX_GRAF];
  chavesVelas(iv, nv);
  for (uint8_t g = 0; g < nGraf; g++) {
    if (!graf[g].precisa) continue;
    int8_t f = fonteVelas(g, nGraf, iv, nv);
    if (f < 0 || graf[f].precisa || !graf[f].n) continue;
    graf[g].n = copiarUltimas(graf[g].v, nv[g], graf[f].v, graf[f].n);
    graf[g].precisa = false;
    chaveGrafico[0] = 0;
  }
  precisaHistorico = false;
  for (uint8_t g = 0; g < nGraf; g++) if (graf[g].precisa) precisaHistorico = true;
}

static bool precisaBusca() { return (ligaGrafico && precisaHistorico) || aberturaPendente() >= 0 || cotacaoInicialPendente() >= 0; }

// 0.6.5: lote: os gráficos sem histórico (um pedido por intervalo; os outros copiam) e, se faltar, a
// abertura do dia, tudo na mesma conexão. Mesmas regras de servidor e de novas tentativas de antes.
// 0.6.6: um passo por chamada (um gráfico ou a abertura), com a conexão aberta entre os passos: o loop
// atende a página e a tela entre eles (na 0.6.5 o lote de 3 gráficos + o WebSocket pararam o loop 6,3 s).
static bool     loteAtivo = false, loteTrocou = false;
static uint8_t  loteTentativa = 0;
static uint32_t loteT0 = 0;

static void encerrarLote() { if (loteAtivo) { loteAtivo = false; tls.stop(); } }

static void buscarHistorico() {
  memVolta |= MV_HIST;
  time_t agora = time(nullptr);
  if (!loteAtivo) {
    loteAtivo = true; loteTentativa = 0; loteTrocou = false; loteT0 = millis();
    loteGraficos = 0; loteVelas = 0; lotePedidosAgora = 0; loteAbertura = false;
    bool primarioEmEspera = histPrimarioFalhouMs && desde(histPrimarioFalhouMs) < HIST_VOLTA_MS;
    if (!primarioEmEspera && histPrimarioFalhouMs) {
      histPrimarioFalhouMs = 0;
      registrarD("histórico: voltando a tentar %s", HOSTS_HIST[histPref]);
    }
    hostHist = primarioEmEspera ? histReserva : histPref;
  }
  const char* iv[MAX_GRAF]; uint8_t nv[MAX_GRAF];
  chavesVelas(iv, nv);
  const char* host = HOSTS_HIST[hostHist];
  hostHistAtual = host;
  uint8_t nivelAntes = nivelDe(host);
  // um passo: o próximo gráfico que pede o próprio histórico ou, sem nenhum, a abertura do dia
  int8_t g = -1;
  if (ligaGrafico)
    for (uint8_t i = 0; i < nGraf && g < 0; i++) if (graf[i].precisa && fonteVelas(i, nGraf, iv, nv) < 0) g = (int8_t)i;
  bool ok = true, passo = false;
  if (g >= 0) {
    passo = true;
    ok = buscarGrafico((uint8_t)g, (uint32_t)agora);
    if (ok) copiarDasFontes();
    if (ok && aberturaPendente() >= 0) aberturasPelasVelas();   // a vela das 00:00 pode ter vindo agora
  }
  else if (aberturaPendente() >= 0 && !aberturasPelasVelas()) { passo = true; ok = buscarAbertura((uint8_t)aberturaPendente()); }
  else if (cotacaoInicialPendente() >= 0) { passo = true; buscarCotacaoInicial((uint8_t)cotacaoInicialPendente()); }   // 0.7.7
  else if (ligaGrafico) copiarDasFontes();  // 0.6.8: os que faltam só copiam de outro já carregado
  // 0.6.8: só continua se este passo buscou algo. Sem nada a buscar (período tirado antes de ser
  // buscado, ou um novo que só copia), o lote termina aqui; até a 0.6.7 ele "continuava" para
  // sempre e o WebSocket nunca abria (aparelho, 29/11 21:00).
  if (ok && passo && precisaBusca()) return;   // continua na próxima volta, na mesma conexão
  tls.stop();
  if (ok) {
    loteAtivo = false;
    if (hostHist == histPref) histPrimarioFalhouMs = 0;
    lotePedidos = lotePedidosAgora;
    historicoOk++;
    histFalhasSeguidas = 0;
    historicoMs = millis() - loteT0;
    if (historicoMs > historicoMsMax) historicoMsMax = historicoMs;
    carimbo(historicoQuando, sizeof historicoQuando);
    precisaHistorico = false;
    if (lotePedidosAgora && (loteGraficos || !loteAbertura))
      registrarD("histórico: %u gráfico(s), %u velas, %u pedido(s) por %s em %lu ms", loteGraficos, loteVelas, lotePedidos,
                HOSTS_HIST[hostHist], (unsigned long)historicoMs);
    return;
  }
  // Falha neste passo: o que já chegou fica (graf[].precisa = false); o resto tenta de novo
  bool subiu = nivelDe(host) > nivelAntes;
  if (!subiu) {
    // 0.5.3: preferido que falha fica em espera por HIST_VOLTA_MS; reserva que falha dá a vez à
    // próxima (na próxima busca também), para não insistir sempre na mesma reserva ruim.
    if (hostHist == histPref) histPrimarioFalhouMs = millis() | 1;
    else histReserva = proximoHist(hostHist);
  }
  if (++loteTentativa < 4 && subiu) {
    registrarD("histórico: nova tentativa já, com %u KB", TAM_RX[nivelDe(host)] / 1024);
    return;
  }
  if (loteTentativa < 4 && !loteTrocou && WiFi.status() == WL_CONNECTED) {
    loteTrocou = true;
    hostHist = histReserva;
    registrarD("histórico: %s falhou (%s); tentando já %s", host, ultimoErro, HOSTS_HIST[hostHist]);
    return;
  }
  loteAtivo = false;
  lotePedidos = lotePedidosAgora;
  historicoFalha++;
  // Nova tentativa automática (com o WebSocket aberto, vigiarWs fecha e reabre para buscar)
  uint32_t e = HIST_ESPERA_MIN_MS << (histFalhasSeguidas > 5 ? 5 : histFalhasSeguidas);
  if (e > HIST_ESPERA_MAX_MS) e = HIST_ESPERA_MAX_MS;
  if (histFalhasSeguidas < 255) histFalhasSeguidas++;
  proximoHistMs = millis() + e;
  registrarD("histórico falhou (%u): %s", histFalhasSeguidas, ultimoErro);
  registrarD("histórico: nova tentativa em %lu s", (unsigned long)(e / 1000));
}

// ---------------------------------------------------------------------------
// WebSocket combinado (um <par>@miniTicker por par em uso)
// ---------------------------------------------------------------------------
static void enviarWs(uint8_t opcode, const char* dados, size_t n) {
  static uint8_t q[160];
  size_t t = wsMontar(q, sizeof q, opcode, (const uint8_t*)dados, n, ESP.random());
  if (t) tls.write(q, t);
}

static void aoQuadroWs(uint8_t op, bool fin, const char* d, uint16_t n, bool cortado, void*) {
  wsUltimaMsgMs = millis();               // qualquer quadro rearma a vigia (armadilha 18 do BTC Status)
  if (!fin || op == WS_CONT || cortado) { wsDescartados++; return; }
  if (op == WS_PING) { wsPings++; enviarWs(WS_PONG, d, n); return; }
  if (op == WS_CLOSE) { snprintf_P(wsMotivoQueda, sizeof wsMotivoQueda, PSTR("fechada pela Binance")); wsFechar = true; return; }
  if (op != WS_TEXTO) return;
  if (strstr_P(d, PSTR("\"24hrMiniTicker\""))) {
    double c, o;
    int8_t slot = parDaMensagem(d, parSim, MAX_PARES);   // 0.7.6: par pelo campo "s"
    if (slot < 0) { parSemPar++; wsDescartados++; }
    else if (campoNumero(d, "c", c) && campoNumero(d, "o", o) && c > 0 && o > 0) {
      wsTickers++;
      wsTentativas = 0;
      // 0.6.5: hora do evento ("E", ms, sem aspas), para as velas e a virada do dia; sem ela, o relógio
      const char* pe = strstr_P(d, PSTR("\"E\":"));
      double tE = pe ? lerNumero(pe + 4, nullptr) : 0;
      time_t ag = time(nullptr);
      novaCotacao((uint8_t)slot, c, o, tE > 1.7e12 ? (uint32_t)(tE / 1000) : ag > 1700000000 ? (uint32_t)ag : 0);
    } else {
      wsDescartados++;                      // preço ≤ 0 não é preço (armadilha 80 do BTC Status)
    }
  } else if (strstr_P(d, PSTR("\"result\""))) {     // resposta à sonda: conexão viva, preço sem mudança
    wsRespostas++;
    sondaRespondida();                     // 0.7.7
    confirmar();
  } else if (strstr_P(d, PSTR("serverShutdown"))) {
    snprintf_P(wsMotivoQueda, sizeof wsMotivoQueda, PSTR("serverShutdown"));
    wsFechar = true;
  } else if (strstr_P(d, PSTR("\"code\"")) || strstr_P(d, PSTR("\"error\""))) {
    snprintf_P(wsMotivoQueda, sizeof wsMotivoQueda, PSTR("erro de controle"));
    wsFechar = true;
  }
}

static bool abrirWs() {
  memVolta |= MV_WS;
  const ServidorWs& s = SERVIDORES_WS[servidorWs];
  if (!abrirTls(s.host, s.porta)) return false;
  uint8_t chave[16];
  for (auto& b : chave) b = (uint8_t)ESP.random();
  char k64[28];
  wsBase64(chave, 16, k64);
  // 0.6.5: só o miniTicker; a vela em curso de cada gráfico vem do preço (velasPorPreco)
  // 0.7.6: um miniTicker por par em uso, no mesmo stream combinado
  char sims[MAX_PARES][TAM_SIMBOLO]; uint8_t ns = 0;
  uint8_t uso = paresEmUso();
  for (uint8_t i = 0; i < MAX_PARES; i++)
    if ((uso & (1u << i)) && parSim[i][0]) memcpy(sims[ns++], parSim[i], TAM_SIMBOLO);
  int n = snprintf_P(trabalho, sizeof trabalho, PSTR("GET /stream?streams="));   // o caminho direto no buffer
  size_t c = caminhoStreams(sims, ns, trabalho + n, sizeof trabalho - n);
  if (!c) c = strlcpy(trabalho + n, "btcbrl@miniTicker", sizeof trabalho - n);
  n += (int)c;
  n += snprintf_P(trabalho + n, sizeof trabalho - n, PSTR(
                   " HTTP/1.1\r\nHost: %s:%u\r\n"
                   "Upgrade: websocket\r\nConnection: Upgrade\r\n"
                   "Sec-WebSocket-Key: %s\r\nSec-WebSocket-Version: 13\r\nUser-Agent: BTC-Clock\r\n\r\n"),
                   s.host, s.porta, k64);
  if (n >= (int)sizeof trabalho) { snprintf_P(ultimoErro, sizeof ultimoErro, PSTR("WS: pedido grande demais")); tls.stop(); return false; }
  if (tls.write((const uint8_t*)trabalho, n) != (size_t)n) { snprintf_P(ultimoErro, sizeof ultimoErro, PSTR("WS: envio")); tls.stop(); return false; }
  uint32_t prazo = millis() + PRAZO_REDE_MS;
  static char lin[96];
  if (lerLinha(lin, sizeof lin, prazo) < 0 || !strstr_P(lin, PSTR(" 101"))) {
    quedaDeBlocoGrande();
    snprintf_P(ultimoErro, sizeof ultimoErro, PSTR("WS: handshake (%.40s)"), lin);
    tls.stop();
    return false;
  }
  while (true) {
    int k = lerLinha(lin, sizeof lin, prazo);
    if (k < 0) { snprintf_P(ultimoErro, sizeof ultimoErro, PSTR("WS: cabeçalho incompleto")); tls.stop(); return false; }
    if (k == 0) break;
  }
  leitorWs.aoQuadro = aoQuadroWs;
  leitorWs.reiniciar();
  wsAberto = true;
  wsFechar = false;
  wsDesdeMs = wsUltimaMsgMs = millis();
  wsSondaMs = 0;
  wsConexoes++;
  return true;
}

static void falhaServidorWs();

// PEDIDA = fechada por nós (busca, troca de par, de servidor ou da CPU, verificação): não conta como falha do
// servidor nem no maior silêncio. 0.8.6: antes isso era deduzido do texto do motivo.
enum class QuedaWs : uint8_t { FALHA, PEDIDA };
// 0.7.7: motivo na flash (PSTR) ou o próprio wsMotivoQueda (a leitura de flash também lê a RAM)
static void quedaWs(PGM_P motivoP, QuedaWs tipo) {
  uint32_t durS = (millis() - wsDesdeMs) / 1000;
  if (durS > wsMaiorConexaoS) wsMaiorConexaoS = durS;
  if (motivoP != wsMotivoQueda) { strncpy_P(wsMotivoQueda, motivoP, sizeof wsMotivoQueda - 1); wsMotivoQueda[sizeof wsMotivoQueda - 1] = 0; }
  bool pedida = tipo == QuedaWs::PEDIDA;
  if (pedida) silencioPausado = true;
  // caiu antes de 60 s (sem ser pedido nosso): conta como falha deste servidor
  if (durS < 60 && !pedida) falhaServidorWs();
  else if (durS >= 60) { wsFalhasServidor = 0; wsTesteVolta = -1; }
  quedaDeBlocoGrande();
  tls.stop();
  wsAberto = false;
  wsQuedas++;
  marcarHistorico();                      // preenche as velas perdidas antes de reconectar
  // 0.8.6: sem falha em espera, busca já; um prazo de mais de 24,8 dias atrás parecia estar no futuro
  if (!histFalhasSeguidas) proximoHistMs = millis();
  static char dq[24];                     // 0.6.4: "15 h 48 min" em vez de "56910 s" (estático: caminho fundo)
  duracao(durS, dq, sizeof dq);
  registrarD("WS: queda após %s (%s)", dq, wsMotivoQueda);
  wsProximaMs = millis();                 // reconecta já; as esperas crescem se falhar
}

static void agendarReconexao() {
  wsTentativas++;
  uint32_t e = 1000UL << (wsTentativas > 7 ? 6 : wsTentativas - 1);
  if (e > WS_ESPERA_MAX_MS) e = WS_ESPERA_MAX_MS;
  e = e / 2 + ESP.random() % (e / 2 + 1);   // ×(0,5–1)
  wsProximaMs = millis() + e;
}

// Falha num servidor do WebSocket (não conectou ou caiu logo): depois de WS_FALHAS_TROCA
// seguidas, passa ao outro endereço (reserva). Fica no que funcionar.
static void falhaServidorWs() {
  if (wsTesteVolta >= 0) {                 // 0.6.3: o preferido falhou no teste de volta
    static char p[40]; snprintf(p, sizeof p, "%s", nomeWs(wsPref));   // nomeWs: um uso por linha; fixo (0.5.9: fora da pilha)
    servidorWs = (uint8_t)wsTesteVolta; wsTesteVolta = -1;
    wsFalhasServidor = 0; wsTentativas = 0;
    wsSaiuPrefMs = millis() | 1;           // próxima tentativa em HIST_VOLTA_MS
    registrarD("WS: %s falhou de novo; voltando a %s (nova tentativa em 30 min)", p, nomeWs(servidorWs));
    return;
  }
  if (++wsFalhasServidor < WS_FALHAS_TROCA) return;
  wsFalhasServidor = 0;
  if (servidorWs == wsPref) wsSaiuPrefMs = millis() | 1;   // volta a tentar o preferido depois de HIST_VOLTA_MS
  servidorWs = (uint8_t)((servidorWs + 1) % N_WS);
  if (servidorWs == wsPref) wsSaiuPrefMs = 0;
  wsTentativas = 0;                        // tenta o próximo logo
  registrarD("WS: %u falhas seguidas; passando a %s", WS_FALHAS_TROCA, nomeWs(servidorWs));
}

// 0.6.3: volta ao preferido, 30 min depois de sair dele ou pelo botão da página. Até a 0.6.2 a volta
// só acontecia na próxima reconexão, e uma reserva estável nunca reconecta: ficava nela para sempre.
// Agora a conexão da reserva é fechada (não conta como falha) e o preferido é tentado uma vez: se não
// conectar ou cair em menos de 60 s, falhaServidorWs volta na hora à reserva (nova tentativa em 30 min).
static void voltarAoPreferidoWs(bool pedido) {
  if (servidorWs == wsPref) return;
  uint8_t reserva = servidorWs;
  if (wsAberto) quedaWs(PSTR("voltar ao preferido"), QuedaWs::PEDIDA);
  servidorWs = wsPref; wsSaiuPrefMs = 0; wsFalhasServidor = 0; wsTentativas = 0;
  wsTesteVolta = (int8_t)reserva;
  wsProximaMs = millis();
  if (pedido) registrarD("WS: voltando a %s (pedido na página)", nomeWs(wsPref));
  else registrarD("WS: voltando a tentar %s (30 min na reserva)", nomeWs(wsPref));
}

// ---------------------------------------------------------------------------
// 0.7.2: verificação de atualização pelo GitHub (releases/latest/download/manifest.txt)
// Medido em 01/12/2026 (ferramentas/medir_github.py): github.com responde 302 duas vezes (latest → tag →
// servidor de arquivos), com cabeçalhos de ~5,8 KB e Location de até ~940 B; aceita o MFLN (registros
// pequenos no buffer de 4 KB); certificado RSA-4096. O servidor de arquivos (Fastly) ignora o MFLN, mas o
// manifesto (< 1 KB) chega num registro pequeno. Uma conexão TLS por vez: o WebSocket é fechado antes.
// ---------------------------------------------------------------------------
static int atuByte(uint32_t prazo) {
  while ((int32_t)(prazo - millis()) > 0) {
    int c = tls.read();
    if (c >= 0) return c;
    if (!tls.connected() && !tls.available()) return -1;
    if (TlsEnxuto::aoEsperar) TlsEnxuto::aoEsperar();
    delay(1);
  }
  return -1;
}

// Cabeçalho lido em fluxo: guarda só o status, o Location (em loc), o Content-Length, o chunked e o
// "Connection: close". Linhas de mais de 3 KB (Content-Security-Policy) passam sem ocupar memória.
// -1 = erro de rede; -2 = Location maior que loc.
static int atuCabecalho(char* loc, size_t locN, long& tam, bool& fechar, bool& chunked, uint32_t prazo,
                        long* rangeIni = nullptr) {   // 0.7.4: locN 0 = Location ignorado; rangeIni = início do Content-Range
  static char lin[48];
  if (lerLinha(lin, sizeof lin, prazo) < 0) return -1;
  int status = 0;
  if ((status = statusHttp(lin)) < 0) return -1;
  if (locN) loc[0] = 0;
  tam = -1; fechar = false; chunked = false;
  if (rangeIni) *rangeIni = -1;
  bool cortado = false;
  while (true) {
    char nome[20]; uint8_t k = 0; int c;
    while ((c = atuByte(prazo)) >= 0 && c != ':' && c != '\n') if (k < sizeof nome - 1) nome[k++] = (char)c;
    if (c < 0) return -1;
    if (k && nome[k - 1] == '\r') k--;
    nome[k] = 0;
    if (c == '\n') { if (!k) break; continue; }
    bool ehLoc = locN && !strcasecmp_P(nome, PSTR("location"));
    char v[24]; uint8_t vi = 0; size_t li = 0; bool comeco = true;
    while ((c = atuByte(prazo)) >= 0 && c != '\n') {
      if (comeco && c == ' ') continue;
      comeco = false;
      if (ehLoc) { if (li + 1 < locN) loc[li++] = (char)c; else cortado = true; }
      else if (vi + 1 < sizeof v) v[vi++] = (char)c;
    }
    if (c < 0) return -1;
    if (ehLoc) { if (li && loc[li - 1] == '\r') li--; loc[li] = 0; continue; }
    if (vi && v[vi - 1] == '\r') vi--;
    v[vi] = 0;
    if (!strcasecmp_P(nome, PSTR("content-length"))) tam = atol(v);
    else if (!strcasecmp_P(nome, PSTR("connection")) && strcasestr(v, "close")) fechar = true;
    else if (!strcasecmp_P(nome, PSTR("transfer-encoding")) && strcasestr(v, "chunked")) chunked = true;
    else if (rangeIni && !strcasecmp_P(nome, PSTR("content-range")) && !strncmp_P(v, PSTR("bytes "), 6)) *rangeIni = atol(v + 6);
  }
  return cortado ? -2 : status;
}

static bool atuErroP(PGM_P fmt, ...) {
  va_list ap; va_start(ap, fmt); vsnprintf_P(atuErro, sizeof atuErro, fmt, ap); va_end(ap);
  return false;
}

// Corpo de um redirecionamento (normalmente vazio): lido inteiro, para a conexão servir ao próximo pedido; sem
// tamanho conhecido ou grande demais, a conexão é fechada. 0.8.6: um só para o manifesto e para o .bin (o do
// .bin lia só o começo do corpo).
static void atuDescartarCorpo(long tam, bool fechar, bool chunked, const char*& aberto, uint32_t prazo) {
  bool ok = !chunked && !fechar && tam >= 0 && tam <= 2048;
  while (ok && tam > 0) {
    size_t k = tam > (long)sizeof trabalho ? sizeof trabalho : (size_t)tam;
    ok = lerBytes(trabalho, k, prazo);
    tam -= (long)k;
  }
  if (!ok) { tls.stop(); aberto = nullptr; }
}

// Location (em loc) → servidor (host) e caminho (copiado para dest, que pode ser o próprio loc)
static bool atuRedirecionar(char* loc, const char*& host, const char*& aberto, char* dest) {
  if (loc[0] == '/') { if (dest != loc) strlcpy(dest, loc, ATU_LOC_MAX); return true; }   // mesmo servidor
  char h[64]; const char* c;
  if (!urlDividir(loc, h, sizeof h, &c)) return atuErroP(PSTR("Location inválido"));
  if (!strcmp(h, GH_HOST)) host = GH_HOST;
  else {
    if (strcmp(h, ghHostB)) {              // outro servidor de arquivos: zera o nível e o último IP dele
      uint8_t i = indiceHost(ghHostB);
      ipHost[i] = 0; nivelHost[i] = 0;
      if (aberto == ghHostB) { tls.stop(); aberto = nullptr; }
      strlcpy(ghHostB, h, sizeof ghHostB);
    }
    host = ghHostB;
  }
  memmove(dest, c, strlen(c) + 1);
  return true;
}

// Segue os redirecionamentos até o manifesto; corpo com até ATU_MAX_MANIFESTO bytes. loc: ATU_LOC_MAX B.
static bool atuBuscar(char* loc, char* corpo, size_t& nCorpo) {
  const char* host = GH_HOST;
  const char* aberto = nullptr;
  strcpy_P(loc, atuAlvoEst ? GH_ESTAVEL : GH_TESTE);   // 0.8.0: o canal é o da variante a instalar
  strcat_P(loc, atuAlvoEst ? PSTR("manifest.txt") : PSTR("manifest_dev.txt"));
  const char* cam = loc;
  for (uint8_t salto = 0; salto < ATU_SALTOS; salto++) {
    if (aberto != host || !tls.connected()) {
      if (!abrirTls(host, 443)) return atuErroP(PSTR("%s"), ultimoErro);
      aberto = host;
    }
    uint32_t prazo = millis() + PRAZO_REDE_MS + 4000;
    // o caminho do Location tem ~900 B: o pedido vai em partes
    int n = snprintf_P(trabalho, sizeof trabalho, PSTR(" HTTP/1.1\r\nHost: %s\r\nUser-Agent: BTC-Clock/" FW_VERSAO
                       "\r\nAccept: */*\r\nConnection: keep-alive\r\n\r\n"), host);
    size_t nc = strlen(cam);
    if (tls.write((const uint8_t*)"GET ", 4) != 4 || tls.write((const uint8_t*)cam, nc) != nc ||
        tls.write((const uint8_t*)trabalho, (size_t)n) != (size_t)n)
      return atuErroP(PSTR("envio para %s"), host);
    long tam; bool fechar, chunked;
    int st = atuCabecalho(loc, ATU_LOC_MAX, tam, fechar, chunked, prazo);   // cam apontava para loc: já foi
    if (st == -2) return atuErroP(PSTR("Location maior que %u B"), ATU_LOC_MAX);
    if (st < 0) {
      char e[32]; int cod = tls.getLastSSLError(e, sizeof e);
      return atuErroP(PSTR("sem resposta de %s (TLS %d, %s)"), host, cod, e);
    }
    if (st == 301 || st == 302 || st == 303 || st == 307 || st == 308) {
      if (!loc[0]) return atuErroP(PSTR("redirecionamento sem Location"));
      atuDescartarCorpo(tam, fechar, chunked, aberto, prazo);
      if (!atuRedirecionar(loc, host, aberto, loc)) return false;
      cam = loc;
      continue;
    }
    if (st == 404) return atuErroP(atuAlvoEst ? PSTR("nenhuma versão publicada na Estável (release latest)")
                                              : PSTR("nenhuma versão publicada no Desenvolvimento (release teste)"));
    if (st != 200) return atuErroP(PSTR("HTTP %d de %s"), st, host);
    if (chunked || tam <= 0 || tam > ATU_MAX_MANIFESTO) return atuErroP(PSTR("manifesto com tamanho inválido (%ld B)"), tam);
    if (!lerBytes(corpo, (size_t)tam, prazo)) return atuErroP(PSTR("manifesto incompleto"));
    nCorpo = (size_t)tam;
    return true;
  }
  return atuErroP(PSTR("redirecionamentos demais"));
}

// Busca e confere o manifesto. buf: ATU_LOC_MAX + ATU_MAX_MANIFESTO B (o Manifesto lido usa o começo dele).
static bool atuObterManifesto(char* buf, Manifesto& out) {
  size_t n = 0;
  if (!atuBuscar(buf, buf + ATU_LOC_MAX, n)) return false;
  tls.stop();
  static_assert(sizeof(Manifesto) <= 512 && 512 + sizeof CHAVE_PUB_N + sizeof CHAVE_PUB_E <= ATU_LOC_MAX, "espaço");
  Manifesto& m = *(Manifesto*)buf;
  // a chave fica na flash; a BearSSL lê byte a byte (sem pgm_read): cópia no espaço livre do Location
  uint8_t* kn = (uint8_t*)buf + 512;
  memcpy_P(kn, CHAVE_PUB_N, sizeof CHAVE_PUB_N);
  memcpy_P(kn + sizeof CHAVE_PUB_N, CHAVE_PUB_E, sizeof CHAVE_PUB_E);
  br_rsa_public_key pk = {kn, sizeof CHAVE_PUB_N, kn + sizeof CHAVE_PUB_N, sizeof CHAVE_PUB_E};
  AtuErro e = manifestoLer(buf + ATU_LOC_MAX, n, pk, m);
  if (e != ATU_OK) return atuErroP(PSTR("%s"), atuErroTexto(e));
  if (&out != &m) out = m;
  return true;
}

static void gravarVerificacao(const char* publicada);
static void verificarAtualizacao() {
  bool manual = atuManual;
  atuPendente = atuManual = false;
  atuVerificando = true;
  memVolta |= MV_HIST;
  atuVezes++;
  atuTentT = agoraParede();
  atuErro[0] = 0;
  uint32_t t0 = millis();
  bool ok = false;
  // Location e manifesto só durante a verificação (heap); o Manifesto lido usa o espaço do Location
  char* loc = (char*)malloc(ATU_LOC_MAX + ATU_MAX_MANIFESTO);
  tlsAtu = true;
  if (!loc) atuErroP(PSTR("sem memória (%u B livres)"), (unsigned)ESP.getFreeHeap());
  else {
    Manifesto& m = *(Manifesto*)loc;
    if (atuObterManifesto(loc, m)) {
      ok = true;
      atuUltimaT = agoraParede();
      rtcGravar(5, atuUltimaT);
      int cmp = versaoComparar(m.versao, FW_VERSAO);
      if (cmp > 0) {
        bool nova = atuEstado != AT_NOVA || strcmp(atuM.versao, m.versao);
        atuM = m;
        atuEstado = AT_NOVA;
        atuCabe = m.tamanho <= ESP.getFreeSketchSpace();
        if (nova || manual)
          registrar("atualização: versão %s disponível (%lu B%s)", m.versao, (unsigned long)m.tamanho,
                    atuCabe ? "" : "; maior que o espaço da OTA: gravar pelo Atualizador");
      } else {
        atuEstado = AT_EM_DIA;
        registrarD("atualização: em dia (publicada: %s, em %lu ms)", m.versao, (unsigned long)(millis() - t0));
      }
      gravarVerificacao(m.versao);         // 0.8.3: antes do free (m está no buffer do Location)
    }
  }
  tls.stop();
  tlsAtu = false;
  free(loc);
  atuDurMs = millis() - t0;
  atuFeitaMs = millis() | 1;
  atuVerificando = false;
  if (ok) atuFalhaMs = 0;
  else {
    atuFalhas++;
    atuFalhaMs = millis() | 1;             // de novo em 1 h (a página pode pedir antes)
    if (atuEstado != AT_NOVA) atuEstado = AT_ERRO;
    registrar("atualização: verificação falhou: %s", atuErro);
  }
}

// Proteção de tela desligada: a verificação vencida acontece num momento sorteado (até 1 h depois)
static void vigiarAtualizacao() {
  if (atuPendente || atuVerificando || protLiga || !atuDevida()) { atuSorteioMs = 0; return; }
  if (!atuSorteioMs) { atuSorteioMs = (millis() + ESP.random() % ATU_SORTEIO_MS) | 1; return; }
  if ((int32_t)(millis() - atuSorteioMs) >= 0) { atuSorteioMs = 0; atuPendente = true; }
}

// Nas esperas pela rede durante a verificação, a passada da proteção continua (cores e o texto piscando)
static void esperaTela() {
  static bool dentro = false;
  if (dentro || protPasso < 0) return;
  dentro = true;
  passoProtecao();
  dentro = false;
}

__attribute__((noinline)) static void vigiarWs() {   // 0.5.9: fora do loop(), para o frame dele não somar no caminho da página
  // 0.6.3: 30 min fora do preferido → volta a ele, com a conexão da reserva aberta ou não
  if (servidorWs != wsPref && wsSaiuPrefMs && desde(wsSaiuPrefMs) >= HIST_VOLTA_MS) voltarAoPreferidoWs(false);
  if (!wsAberto) {
    if ((int32_t)(millis() - wsProximaMs) < 0) return;
    // 0.5.0: histórico só com a hora certa (NTP): sem ela seria um pedido único de até ~13 KB.
    // 0.5.1: na partida, espera o NTP por até 15 s antes de abrir o WebSocket, para o histórico vir
    // antes (senão o WebSocket abria e caía logo para buscar o histórico); sem Gráfico, nada de histórico.
    // 0.5.6: "hora certa" também pelo relógio do sistema: o aviso do NTP (ntpOk) chega depois, por uma
    // função agendada, e o WebSocket podia abrir nesse meio-tempo
    bool hora = ntpOk || time(nullptr) > 1700000000;
    if (((ligaGrafico && precisaHistorico) || varDia) && !hora && desde(wifiOkDesdeMs) < 15000) return;
    if (hora) conferirDia();               // 0.6.5: a abertura do dia vem antes do WebSocket, se faltar
    if (loteAtivo && !precisaBusca()) encerrarLote();   // a configuração mudou no meio do lote
    // 0.7.2: verificação de atualização (WebSocket fechado; não no meio de um lote do histórico)
    if (atuPendente && !loteAtivo && (hora || atuManual)) {
      TlsEnxuto::aoEsperar = esperaTela;
      verificarAtualizacao();
      TlsEnxuto::aoEsperar = nullptr;
      return;
    }
    // 0.6.6: um passo do lote por volta; o WebSocket só abre numa volta depois do fim do lote
    if (precisaBusca() && hora && (int32_t)(millis() - proximoHistMs) >= 0) { buscarHistorico(); return; }
    static bool primeiraAbertura = true;   // diagnóstico: por que abriria antes do histórico na partida
    if (primeiraAbertura) {
      primeiraAbertura = false;
      if (precisaBusca())
        registrarD("WS: abrindo antes do histórico (NTP %s, hora %s, Wi-Fi há %lu s, busca em %ld s)", ntpOk ? "ok" : "não",
                  time(nullptr) > 1700000000 ? "ok" : "não", (unsigned long)((desde(wifiOkDesdeMs)) / 1000),
                  (long)((int32_t)(proximoHistMs - millis()) / 1000));
    }
    if (abrirWs()) {                       // abrirTls fecha antes a conexão do histórico (uma TLS por vez)
      if (wsTentativas) registrarD("WS: conectado a %s após %lu tentativa(s) (handshake %lu ms)",
                                  nomeWs(servidorWs), (unsigned long)wsTentativas, (unsigned long)handshakeMs);
      else registrarD("WS: conectado a %s (handshake %lu ms)", nomeWs(servidorWs), (unsigned long)handshakeMs);
      return;
    }
    registrarD("WS: não conectou a %s (%s)", nomeWs(servidorWs), ultimoErro);
    agendarReconexao();
    falhaServidorWs();
    return;
  }
  static uint8_t tmp[128];
  int disp;
  while (!wsFechar && (disp = tls.available()) > 0) {
    int k = tls.read(tmp, disp > (int)sizeof tmp ? sizeof tmp : (size_t)disp);
    if (k <= 0) break;
    leitorWs.alimentar(tmp, (size_t)k);
  }
  if (wsFechar) { quedaWs(wsMotivoQueda, QuedaWs::FALHA); return; }
  if (wsTesteVolta >= 0 && millis() - wsDesdeMs >= 60000) {   // 0.6.3: o preferido aguentou 60 s
    wsTesteVolta = -1;
    registrarD("WS: de volta a %s", nomeWs(servidorWs));
  }
  if (atuPendente) { quedaWs(PSTR("verificar atualizações"), QuedaWs::PEDIDA); return; }   // 0.7.2: uma TLS por vez
  if (precisaBusca() && (ntpOk || time(nullptr) > 1700000000) && (int32_t)(millis() - proximoHistMs) >= 0) {   // histórico pendente: buscar
    // (uma TLS por vez; a reconexão busca antes de abrir)
    quedaWs(ligaGrafico && precisaHistorico ? PSTR("buscar o histórico") : aberturaPendente() >= 0 ? PSTR("buscar a abertura do dia") : PSTR("buscar a cotação inicial"),
            QuedaWs::PEDIDA);
    return;
  }
  if (!tls.connected()) { quedaWs(PSTR("conexão fechada"), QuedaWs::FALHA); return; }
  uint32_t agoraMs = millis();
  uint32_t silencio = agoraMs - wsUltimaMsgMs;   // nenhum quadro, nem ping
  uint32_t base = (int32_t)(ultimoOkMs - wsDesdeMs) > 0 ? ultimoOkMs : wsDesdeMs;
  uint32_t semConfirmar = agoraMs - base;        // 0.7.3: sem cotação nem resposta à sonda
  if (silencio > WS_SILENCIO_MS) { quedaWs(PSTR("silêncio"), QuedaWs::FALHA); return; }
  if (wsSondaMs && agoraMs - wsSondaMs > WS_SONDA_PRAZO_MS) { quedaWs(PSTR("sonda sem resposta"), QuedaWs::FALHA); return; }
  if (semConfirmar > wsSondaIntMs && !wsSondaMs) {   // par calado sem negociação: sonda (0.7.7: intervalo ajustável)
    static char m[48];
    int n = snprintf_P(m, sizeof m, PSTR("{\"method\":\"LIST_SUBSCRIPTIONS\",\"id\":%lu}"), (unsigned long)++wsIdSonda);
    enviarWs(WS_TEXTO, m, n);
    wsSondas++;
    wsSondaMs = millis();
  }
}

// 0.6.5: virada do dia local. Com o stream aberto e uma cotação de até 30 s antes da meia-noite, a 1ª
// cotação do dia novo é a abertura; senão (partida, WebSocket fora na virada, ou nenhuma cotação em 60 s)
// ela é buscada (só com a variação no dia ligada): pelas velas carregadas ou pela vela de 1 h das 00:00.
// 0.7.7: tudo por par (cada um com a sua última cotação antes da meia-noite); só os da Principal buscam.
static void conferirDia() {
  time_t t = time(nullptr);
  if (t < 1700000000) return;
  uint32_t d0 = meiaNoiteLocal((uint32_t)t, FUSO_S);
  if (d0 == aberturaDiaT) {
    for (uint8_t i = 0; i < MAX_PARES; i++) {
      Abertura& a = parCot[i].ab;
      if (!a.espera || desde(a.esperaMs) <= 60000) continue;
      a.espera = false;
      registrarD("abertura do dia (%s): sem cotação 60 s depois da meia-noite; buscando", parCot[i].info.rotulo);
      if (ehPrincipal(i)) pedirAbertura(i);
    }
    return;
  }
  aberturaDiaT = d0;
  for (uint8_t i = 0; i < MAX_PARES; i++) {
    Abertura& a = parCot[i].ab;
    a.v = 0; a.origem = AB_NENHUMA; a.precisa = false;
    a.espera = wsAberto && a.tickerT && a.tickerT < d0 && d0 - a.tickerT <= 30;
    if (a.espera) a.esperaMs = millis() | 1;
    else if (ehPrincipal(i)) pedirAbertura(i);
  }
}

// 0.6.5: liga/desliga a variação no dia; ligada no meio do dia sem a abertura: das velas ou buscada
static void escolherVarDia(bool vd) {
  if (vd == varDia) return;
  varDia = vd;
  if (!vd) { for (uint8_t i = 0; i < MAX_PARES; i++) parCot[i].ab.precisa = false; return; }
  for (uint8_t i = 0; i < nPrinc; i++) pedirAbertura(princSlot[i]);
}

static void vigiarCotacao() {
  if (WiFi.status() != WL_CONNECTED) { wifiOkDesdeMs = 0; return; }
  if (!wifiOkDesdeMs) wifiOkDesdeMs = millis() | 1;
  static uint32_t dnsConferidoMs = 0;     // o DHCP pode repor o DNS do roteador na renovação
  if (!dnsConferidoMs || desde(dnsConferidoMs) > 30000) { dnsConferidoMs = millis() | 1; ajustarServidoresDns(); }
  conferirDia();
  vigiarWs();
}

// 0.6.5: gráficos em ordem de duração (no máximo MAX_GRAF). Os que já estavam mantêm as velas; os novos
// copiam de um com a mesma vela da Binance ou buscam o histórico. 0.7.7: lista livre (período, par).
static void montarGraficos(const uint8_t* lPer, const uint8_t* lPar, uint8_t k, bool partida) {
  uint32_t dur[N_PERIODOS];
  for (uint8_t i = 0; i < N_PERIODOS; i++) dur[i] = (uint32_t)PER(i).n * PER(i).seg;
  uint8_t ix[MAX_GRAF], per[MAX_GRAF], par[MAX_GRAF];
  if (k > MAX_GRAF) k = MAX_GRAF;
  ordenarGraficos(lPer, k, dur, ix);
  graficosMask = 0;
  for (uint8_t i = 0; i < k; i++) { per[i] = lPer[ix[i]]; par[i] = lPar[ix[i]]; graficosMask |= (uint8_t)(1u << per[i]); }
  uint8_t novos = reordenarGraficos(graf, nGraf, per, par, k);
  if (grafAtivo >= nGraf) grafAtivo = 0;
  passoRodizio = 0xFF;
  chaveGrafico[0] = 0;
  if (!novos || partida) { if (partida) precisaHistorico = true; return; }
  copiarDasFontes();
  if (!precisaHistorico) return;           // os novos vieram das velas de outro gráfico
  histFalhasSeguidas = 0;
  proximoHistMs = millis();
  if (!ligaGrafico) return;                // com o Gráfico desligado, o histórico vem ao religar
  if (wsAberto) quedaWs(PSTR("troca de período"), QuedaWs::PEDIDA);
  wsTentativas = 0;
  wsProximaMs = millis();
}

static void textoGraficos(char* out, size_t n) {   // "1d BTC/BRL, 1d ETH/BRL" (0.7.7: com o par)
  out[0] = 0;
  for (uint8_t g = 0; g < nGraf; g++) {
    if (g) strlcat(out, ", ", n);
    strlcat(out, PER(graf[g].per).id, n);
    strlcat(out, " ", n);
    strlcat(out, parCot[graf[g].par].info.rotulo, n);
  }
}
static void textoPrincipal(char* out, size_t n) {  // "BTC/BRL, ETH/BRL" (0.7.7)
  out[0] = 0;
  for (uint8_t i = 0; i < nPrinc; i++) { if (i) strlcat(out, ", ", n); strlcat(out, parCot[princSlot[i]].info.rotulo, n); }
}

// ---------------------------------------------------------------------------
// Configuração salva (fase 4): setor da EEPROM do original, depois dos 512 B dele (config.h)
// As mudanças valem na hora; só vão para a flash com "Salvar" (senha e Wi-Fi: na hora).
// ---------------------------------------------------------------------------
extern "C" uint32_t _EEPROM_start;
static bool flLer(uint32_t e, uint32_t* b, size_t n) { return ESP.flashRead(e, b, n); }
static bool flGravar(uint32_t e, const uint32_t* b, size_t n) { return ESP.flashWrite(e, b, n); }
static bool flApagar(uint32_t s) { return ESP.flashEraseSector(s); }
static const FlashOps FLASH_CFG = {flLer, flGravar, flApagar};
static bool setorConfere() { return (uint32_t)&_EEPROM_start - 0x40200000UL == CFG_SETOR; }

static void padraoConfig(ConfigDados& d) {
  memset(&d, 0, sizeof d);
  d.ligaPrincipal = d.ligaGrafico = 1;
  d.durPrincipalS = DUR_PRINCIPAL_S; d.durGraficoS = DUR_GRAFICO_S;
  d.periodo = PERIODO_PADRAO; d.brilho = 60;
  d.graficos = 1u << PERIODO_PADRAO;      // 0.6.5 (a crc do padrão confere com o estado restaurado)
  d.protecao = 0; d.protecaoMin = 60; d.protecaoS = PROT_S_FIXO;
  d.cpuMhz = 80;
  // wsServidor, histServidor e dnsIp = 0: os padrões (data-stream.binance.vision, api.binance.com, 9.9.9.9)
  // senha: vazia aqui; aplicarConfig gera uma aleatória (não há senha fixa de fábrica desde a 0.4.6)
}

static void juntarConfig(ConfigDados& d) {
  memset(&d, 0, sizeof d);
  d.ligaPrincipal = ligaPrincipal; d.ligaGrafico = ligaGrafico;
  d.durPrincipalS = durPrincipalS; d.durGraficoS = durGraficoS;
  d.periodo = graf[0].per; d.brilho = brilho;   // o mais curto (uma versão anterior lê só este)
  d.graficos = graficosMask;
  d.opcoes = (varDia ? CFG_OP_VAR_DIA : 0) | (intercalar ? CFG_OP_INTERCALAR : 0) |
             (atuLiga ? 0 : CFG_OP_SEM_VERIFICAR) | (atuAuto ? CFG_OP_ATU_AUTO : 0) | (atuTesteCfg ? CFG_OP_CANAL_TESTE : 0);
  d.protecao = protLiga; d.protecaoMin = protMin; d.protecaoS = protS;
  d.cpuMhz = cpuMhz;
  d.wsServidor = wsPref;
  d.histServidor = histPref;
  d.dnsIp = dnsDhcp ? DNS_CFG_DHCP : dnsPrincipal == DNS_QUAD9 ? 0 : (uint32_t)dnsPrincipal;
  d.senhaNaoVista = senhaNaoVista;
  for (uint8_t i = 0; i < MAX_PARES; i++) strlcpy(d.pares[i], parSim[i], sizeof d.pares[i]);   // 0.7.6
  d.telasV = 1;                            // 0.7.7: Principal com até 3 pares e gráficos livres
  for (uint8_t i = 0; i < nPrinc; i++) d.princ[i] = (uint8_t)(princSlot[i] + 1);
  for (uint8_t g = 0; g < MAX_GRAF; g++) d.grafPer[g] = GRAF_VAZIO;
  for (uint8_t g = 0; g < nGraf; g++) { d.grafPer[g] = graf[g].per; d.grafPar[g] = graf[g].par; }
  d.parPrincipal = princSlot[0];           // formato da 0.7.6 (quem voltar a ela): 1 par por período
  for (int8_t g = (int8_t)nGraf - 1; g >= 0; g--) {
    uint8_t i = graf[g].per;
    d.parPeriodos = (uint16_t)((d.parPeriodos & ~(3u << (2 * i))) | ((graf[g].par & 3u) << (2 * i)));
  }
  strlcpy(d.senha, senhaWeb, sizeof d.senha);
  strlcpy(d.ssid, ssidCfg, sizeof d.ssid);
  strlcpy(d.wifiSenha, passCfg, sizeof d.wifiSenha);
  d.salvaT = cfgSalvaT;
  d.wifiTrocaT = wifiTrocaT;
  d.atuVerifT = atuSalvoT;                 // 0.8.3: o que já está na flash (não é mudança do usuário)
  memcpy(d.atuVer, atuSalvoVer, 3);
}

static bool senhaValida(const char* s) {
  size_t n = strlen(s);
  if (n < 8 || n > 32) return false;
  for (; *s; s++) if (*s < 0x21 || *s > 0x7E) return false;   // ASCII visível, sem espaço
  return true;
}

// IPv4 que pode ser um DNS: não 0.x, não 127.x, nem multicast/reservado/broadcast (224 em diante)
static bool dnsUtil(const IPAddress& a) { return a[0] != 0 && a[0] != 127 && a[0] < 224; }

// 0.7.7: põe em uso a tabela de pares, os pares da Principal (pS, até 3) e os gráficos (gPer/gPar, até 3).
// Posição da tabela com outro símbolo: cotação, abertura e velas dela recomeçam. Par novo na Principal:
// cotação inicial e abertura do dia; gráfico novo ou com outro par: histórico. O WebSocket é refeito
// quando entra um par no stream ou quando há algo a buscar.
static void aplicarTelas(const char (*sims)[TAM_SIMBOLO], uint8_t nP, const uint8_t* pS, uint8_t nG, const uint8_t* gPer,
                         const uint8_t* gPar, bool partida) {
  char antesP[MAX_PARES][TAM_SIMBOLO]; uint8_t nAntesP = nPrinc;
  for (uint8_t i = 0; i < nPrinc; i++) memcpy(antesP[i], parSim[princSlot[i]], TAM_SIMBOLO);
  char antesG[64]; textoGraficos(antesG, sizeof antesG);
  uint8_t usoAntes = paresEmUso();
  char streamAntes[MAX_PARES][TAM_SIMBOLO]; uint8_t nAntes = 0;
  for (uint8_t i = 0; i < MAX_PARES; i++) if (usoAntes & (1u << i)) memcpy(streamAntes[nAntes++], parSim[i], TAM_SIMBOLO);
  for (uint8_t i = 0; i < MAX_PARES; i++) {
    if (!strcmp(parSim[i], sims[i])) continue;
    parCot[i] = ParCot();                  // posição com outro símbolo: sem cotação nem abertura
    for (uint8_t g = 0; g < nGraf; g++) if (graf[g].par == i) { graf[g].n = 0; graf[g].precisa = true; precisaHistorico = true; }
    strlcpy(parSim[i], sims[i], TAM_SIMBOLO);
  }
  atualizarInfoPares();
  nPrinc = nP ? nP : 1;
  memcpy(princSlot, pS, nPrinc);
  if (princAtivo >= nPrinc) princAtivo = 0;
  montarGraficos(gPer, gPar, nG, partida);
  if (partida) return;
  bool mudouP = nAntesP != nPrinc;
  for (uint8_t i = 0; i < nPrinc; i++) {
    bool tinha = false;
    for (uint8_t k = 0; k < nAntesP; k++) if (!strcmp(antesP[k], parSim[princSlot[i]])) tinha = true;
    if (!tinha) { mudouP = true; pedirAbertura(princSlot[i]); }
    if (i < nAntesP && strcmp(antesP[i], parSim[princSlot[i]])) mudouP = true;
  }
  char l[64];
  if (mudouP) { textoPrincipal(l, sizeof l); registrarD("Principal: %s", l); }
  textoGraficos(l, sizeof l);
  if (strcmp(l, antesG)) registrarD("gráficos: %s", l);
  if (ligaGrafico && precisaHistorico) copiarDasFontes();
  uint8_t uso = paresEmUso(); bool streamMudou = false;
  for (uint8_t i = 0; i < MAX_PARES; i++) {
    if (!(uso & (1u << i))) continue;
    bool tinha = false;
    for (uint8_t k = 0; k < nAntes; k++) if (!strcmp(streamAntes[k], parSim[i])) tinha = true;
    if (!tinha) streamMudou = true;
  }
  bool buscar = precisaBusca();
  if (buscar) { histFalhasSeguidas = 0; proximoHistMs = millis(); }
  if ((streamMudou || buscar) && wsAberto) quedaWs(PSTR("troca de par"), QuedaWs::PEDIDA);
  if (streamMudou || buscar) { wsTentativas = 0; wsProximaMs = millis(); }
  passoRodizio = 0xFF; chaveGrafico[0] = 0; redesenhar = true;
}

// Tabela, Principal e gráficos salvos, conferidos. Símbolo inválido = livre; tudo livre = BTCBRL; tela
// que aponta para uma posição livre = a 1ª ocupada. Configuração da 0.7.6 ou anterior (telasV = 0): o
// par da Principal e um gráfico por período marcado, com o par dele.
static void telasDaConfig(const ConfigDados& d, char (*sims)[TAM_SIMBOLO], uint8_t& nP, uint8_t* pS, uint8_t& nG,
                          uint8_t* gPer, uint8_t* gPar) {
  int8_t primeira = -1;
  for (uint8_t i = 0; i < MAX_PARES; i++) {
    char tmp[TAM_SIMBOLO]; memcpy(tmp, d.pares[i], TAM_SIMBOLO); tmp[TAM_SIMBOLO - 1] = 0;
    if (!normalizarSimbolo(tmp, sims[i])) sims[i][0] = 0;
    else if (primeira < 0) primeira = (int8_t)i;
  }
  if (primeira < 0) { strcpy_P(sims[0], PSTR(SIMBOLO_PADRAO)); primeira = 0; }
  auto ok = [&](uint8_t p) { return p < MAX_PARES && sims[p][0]; };
  nP = 0; nG = 0;
  if (d.telasV == 1) {
    for (uint8_t i = 0; i < 3; i++) {
      uint8_t v = d.princ[i];
      if (!v || !ok(v - 1)) continue;
      bool rep = false; for (uint8_t k = 0; k < nP; k++) if (pS[k] == v - 1) rep = true;
      if (!rep) pS[nP++] = v - 1;
    }
    for (uint8_t i = 0; i < 3; i++) {
      if (d.grafPer[i] >= N_PERIODOS || !ok(d.grafPar[i])) continue;
      bool rep = false; for (uint8_t k = 0; k < nG; k++) if (gPer[k] == d.grafPer[i] && gPar[k] == d.grafPar[i]) rep = true;
      if (!rep) { gPer[nG] = d.grafPer[i]; gPar[nG] = d.grafPar[i]; nG++; }
    }
  } else {
    pS[nP++] = ok(d.parPrincipal) ? d.parPrincipal : (uint8_t)primeira;
    uint8_t mask = d.graficos & (uint8_t)((1u << N_PERIODOS) - 1);
    if (!mask) mask = (uint8_t)(1u << (d.periodo < N_PERIODOS ? d.periodo : PERIODO_PADRAO));
    for (uint8_t i = 0; i < N_PERIODOS && nG < MAX_GRAF; i++) {
      if (!(mask & (1u << i))) continue;
      uint8_t p = (uint8_t)((d.parPeriodos >> (2 * i)) & 3);
      gPer[nG] = i; gPar[nG] = ok(p) ? p : pS[0]; nG++;
    }
  }
  if (!nP) pS[nP++] = (uint8_t)primeira;
  if (!nG) { gPer[0] = PERIODO_PADRAO; gPar[0] = pS[0]; nG = 1; }
}

// 0.5.3: servidores preferidos do WebSocket e do histórico. O preferido é usado primeiro; se falhar, as
// reservas (os outros, na ordem da lista) e, depois de HIST_VOLTA_MS, ele de novo.
// Fora da partida: o WebSocket reconecta ao preferido novo, e o histórico é buscado já pelo novo
// (com o Gráfico ligado), para o resultado aparecer logo no log e no Diagnóstico.
// 0.6.3: escolher de novo o preferido que está fora de uso (falhou) volta a ele na hora; até a 0.6.2 o
// pedido era ignorado (o preferido "não mudou") e a página não tinha como voltar.
static void escolherServidores(uint8_t ws, uint8_t hist, bool partida) {
  if (!partida && ws == wsPref && servidorWs != wsPref) {
    voltarAoPreferidoWs(true);
  } else if (partida || ws != wsPref) {
    bool mudou = ws != servidorWs;
    wsPref = servidorWs = ws; wsSaiuPrefMs = 0; wsFalhasServidor = 0; wsTesteVolta = -1;
    if (!partida) {
      registrarD("WS: servidor preferido %s", nomeWs(ws));
      if (wsAberto && mudou) quedaWs(PSTR("servidor escolhido"), QuedaWs::PEDIDA);
      wsTentativas = 0;
      wsProximaMs = millis();
    }
  }
  if (!partida && hist == histPref && histPrimarioFalhouMs) {   // 0.6.3: volta ao preferido na hora
    histPrimarioFalhouMs = 0;
    registrarD("histórico: voltando a %s (pedido na página)", HOSTS_HIST[histPref]);
    if (ligaGrafico) { precisaHistorico = true; histFalhasSeguidas = 0; proximoHistMs = millis(); }
  } else if (partida || hist != histPref) {
    histPref = hist; histReserva = proximoHist(hist); histPrimarioFalhouMs = 0;
    if (!partida) {
      registrarD("histórico: servidor preferido %s", HOSTS_HIST[hist]);
      if (ligaGrafico) { precisaHistorico = true; histFalhasSeguidas = 0; proximoHistMs = millis(); }
    }
  }
}

// Aplica (com conferência de faixa: um valor fora dela fica no padrão). partida = antes do Wi-Fi/tela.
static void aplicarConfig(const ConfigDados& d, bool partida) {
  ConfigDados p; padraoConfig(p);
  bool lp = d.ligaPrincipal, lg = d.ligaGrafico;
  if (!lp && !lg) lp = true;
  if (lg && !ligaGrafico && !partida) { marcarHistorico(); histFalhasSeguidas = 0; proximoHistMs = millis(); chaveGrafico[0] = 0; }
  ligaPrincipal = lp; ligaGrafico = lg;
  durPrincipalS = d.durPrincipalS >= 1 && d.durPrincipalS <= 3600 ? d.durPrincipalS : p.durPrincipalS;
  durGraficoS = d.durGraficoS >= 1 && d.durGraficoS <= 3600 ? d.durGraficoS : p.durGraficoS;
  passoRodizio = 0xFF;
  {                                        // 0.7.7: pares, Principal e gráficos
    char sims[MAX_PARES][TAM_SIMBOLO]; uint8_t nP, pS[MAX_PARES], nG, gPer[MAX_GRAF], gPar[MAX_GRAF];
    telasDaConfig(d, sims, nP, pS, nG, gPer, gPar);
    aplicarTelas(sims, nP, pS, nG, gPer, gPar, partida);
  }
  intercalar = (d.opcoes & CFG_OP_INTERCALAR) != 0;
  atuLiga = (d.opcoes & CFG_OP_SEM_VERIFICAR) == 0;   // 0.7.2
  atuAuto = (d.opcoes & CFG_OP_ATU_AUTO) != 0;
  atuTesteCfg = (d.opcoes & CFG_OP_CANAL_TESTE) != 0;   // 0.8.0: sem efeito (o canal é a variante); guardada como veio
  bool vd = (d.opcoes & CFG_OP_VAR_DIA) != 0;
  escolherVarDia(vd);
  uint8_t br = d.brilho >= 1 && d.brilho <= 100 ? d.brilho : p.brilho;
  if (partida) brilho = br; else aplicarBrilho(br);
  protLiga = d.protecao != 0;
  protMin = d.protecaoMin >= 1 && d.protecaoMin <= 1440 ? d.protecaoMin : p.protecaoMin;
  protS = PROT_S_FIXO;                     // 0.7.2: 10 s fixos (o campo salvo fica sem uso)
  agendarProtecao();
  cpuMhz = d.cpuMhz == 160 ? 160 : 80;     // o loop aplica (preloop_update_frequency)
  escolherServidores(d.wsServidor < N_WS ? d.wsServidor : 0, d.histServidor < N_HIST ? d.histServidor : 0, partida);
  bool dh = d.dnsIp == DNS_CFG_DHCP;       // 0.7.6
  IPAddress dn = dh ? (dnsRoteador.isSet() ? dnsRoteador : DNS_QUAD9) : d.dnsIp && dnsUtil(IPAddress(d.dnsIp)) ? IPAddress(d.dnsIp) : DNS_QUAD9;
  if (dn != dnsPrincipal || dh != dnsDhcp) { dnsPrincipal = dn; dnsDhcp = dh; if (!partida) ajustarServidoresDns(true); }
  if (!partida) aplicarBrilho(brilho);     // limite de 50% a 160 MHz
  char sn[33]; strlcpy(sn, d.senha, sizeof sn);
  if (senhaValida(sn)) {
    strlcpy(senhaWeb, sn, sizeof senhaWeb);
    senhaNaoVista = d.senhaNaoVista != 0;
    if (senhaNaoVista) senhaTelaDesdeMs = millis();
  } else if (partida) {
    senhaGerarNaPartida = true;              // sem senha válida: gerar com o rádio ligado
  } else {
    gerarSenha(senhaWeb);                    // em funcionamento o rádio já está ligado
    senhaNaoVista = true; senhaTelaDesdeMs = millis();
  }
  strlcpy(ssidCfg, d.ssid, sizeof ssidCfg);       // a rede só muda na próxima partida/queda
  strlcpy(passCfg, d.wifiSenha, sizeof passCfg);
  cfgSalvaT = d.salvaT;
  wifiTrocaT = d.wifiTrocaT;
  redesenhar = true;
}

static uint32_t agoraParede() {            // s desde 1970, ou 0 sem NTP
  time_t t = time(nullptr);
  return ntpOk && t > 1700000000 ? (uint32_t)t : 0;
}

static void textoHora(uint32_t t, char* out, size_t n) {   // "23/11 18:30"
  time_t tt = t; struct tm lt; localtime_r(&tt, &lt);
  snprintf_P(out, n, PSTR("%02d/%02d %02d:%02d"), lt.tm_mday, lt.tm_mon + 1, lt.tm_hour, lt.tm_min);
}

static uint32_t crcAtual() { ConfigDados d; juntarConfig(d); return cfgCrc(&d, sizeof d); }

static void partidaAposApagar();
// 0.8.3: versão "x.y.z" <-> 3 bytes (cada casa vai até 9; 0.0.0 = nenhuma)
static bool versaoEmBytes(const char* v, uint8_t* b) {
  if (!v) return false;
  unsigned n[3] = {0, 0, 0};
  for (uint8_t i = 0; i < 3; i++) {        // sem sscanf (0.7.8): só dígitos e pontos, exatamente 3 casas
    if (*v < '0' || *v > '9') return false;
    while (*v >= '0' && *v <= '9') { n[i] = n[i] * 10 + (unsigned)(*v++ - '0'); if (n[i] > 255) return false; }
    if (i < 2 && *v++ != '.') return false;
  }
  if (*v || !(n[0] | n[1] | n[2])) return false;
  b[0] = (uint8_t)n[0]; b[1] = (uint8_t)n[1]; b[2] = (uint8_t)n[2];
  return true;
}

// 0.8.3: partida: a hora da última verificação e a versão encontrada vêm da configuração salva quando a RTC
// não as tem (ficou sem energia). Versão encontrada mais nova que esta: aviso "Instalar agora" (e a
// automática) já na partida; a instalação baixa e confere o manifesto assinado de novo.
static void lerVerificacaoSalva(const ConfigDados& d) {
  atuSalvoT = d.atuVerifT;
  memcpy(atuSalvoVer, d.atuVer, 3);
  if (!atuUltimaT && atuSalvoT) {
    atuUltimaT = atuSalvoT;
    rtcGravar(5, atuUltimaT);
    char h[20]; textoHora(atuUltimaT, h, sizeof h);
    registrar("atualização: última verificação lida da configuração (%s)", h);
  }
  if (atuEstado == AT_NUNCA && (atuSalvoVer[0] | atuSalvoVer[1] | atuSalvoVer[2])) {
    char v[12];
    snprintf_P(v, sizeof v, PSTR("%u.%u.%u"), atuSalvoVer[0], atuSalvoVer[1], atuSalvoVer[2]);
    if (versaoComparar(v, FW_VERSAO) > 0) {
      memset(&atuM, 0, sizeof atuM);
      strlcpy(atuM.versao, v, sizeof atuM.versao);
      atuCabe = true;                      // o tamanho só vem do manifesto: a instalação confere
      atuEstado = AT_NOVA;
      registrar("atualização: versão %s encontrada antes (lida da configuração)", v);
    } else atuEstado = AT_EM_DIA;
  }
}

// 0.8.3: depois de uma verificação que respondeu, grava a hora e a versão publicada na configuração salva,
// regravando o ÚLTIMO REGISTRO SALVO com só esses campos trocados (mudanças da página ainda não salvas não
// entram). Só com configuração salva; só se a versão mudou ou a hora gravada tem 1 dia ou mais.
static void gravarVerificacao(const char* publicada) {
  uint8_t vb[3];
  if (!cfgExiste || !atuUltimaT || !versaoEmBytes(publicada, vb)) return;
  bool mudouVer = memcmp(vb, atuSalvoVer, 3) != 0;
  if (!mudouVer && atuSalvoT && atuUltimaT >= atuSalvoT && atuUltimaT - atuSalvoT < ATU_GRAVAR_S) return;
  if (!setorConfere()) return;
  Config* c = (Config*)calloc(1, sizeof(Config));
  if (!c) { registrar("atualização: verificação não gravada na configuração (sem memória)"); return; }
  int8_t slot;
  if (!cfgCarregar(FLASH_CFG, *c, slot) || c->seq != cfgSeq) {
    registrar("atualização: verificação não gravada (configuração salva não confere)");
  } else {
    bool igualAntes = crcAtual() == cfgCrcSalvo;
    c->d.atuVerifT = atuUltimaT;
    memcpy(c->d.atuVer, vb, 3);
    bool apagou;
    CfgResultado r = cfgSalvar(FLASH_CFG, *c, cfgSeq, slot, apagou);
    if (apagou) partidaAposApagar();
    if (r == CFG_OK) {
      cfgSeq = c->seq; cfgSlot = slot;
      atuSalvoT = atuUltimaT; memcpy(atuSalvoVer, vb, 3);
      cfgCrcSalvo = igualAntes ? crcAtual() : cfgCrc(&c->d, sizeof c->d);
      registrarD("atualização: verificação gravada na configuração (gravação %lu, posição %d)%s", (unsigned long)cfgSeq, slot,
                 apagou ? "; setor apagado" : "");
    } else registrar("atualização: verificação não gravada: %s", cfgTexto(r));
  }
  memset(c, 0, sizeof(Config));            // não deixa senhas no heap
  free(c);
}

static void carregarConfig() {
  ConfigDados p; padraoConfig(p);
  cfgCrcPadrao = cfgCrc(&p, sizeof p);
  if (!setorConfere()) {
    snprintf_P(cfgErro, sizeof cfgErro, PSTR("setor da EEPROM fora de 0x3FB000"));
    aplicarConfig(p, true);
    return;
  }
  Config* cfgBuf = (Config*)calloc(1, sizeof(Config));   // só durante a leitura
  if (!cfgBuf) { aplicarConfig(p, true); return; }
  cfgExiste = cfgCarregar(FLASH_CFG, *cfgBuf, cfgSlot);
  if (cfgExiste) {
    cfgSeq = cfgBuf->seq;
    aplicarConfig(cfgBuf->d, true);
    lerVerificacaoSalva(cfgBuf->d);        // 0.8.3: antes do crcAtual (juntarConfig repete estes campos)
    cfgCrcSalvo = crcAtual();
    registrarD("configuração carregada (gravação %lu, posição %d)", (unsigned long)cfgSeq, cfgSlot);
  } else {
    aplicarConfig(p, true);
    registrarD("sem configuração salva: padrões");
  }
  memset(cfgBuf, 0, sizeof(Config));       // não deixa senhas no heap
  free(cfgBuf);
}

static void registrarRodizioPendente();

// 0.6.9: o setor foi apagado (o registro de partidas zera junto): esta partida volta à posição 0
static void partidaAposApagar() {
  if (partidaIdx < 0) return;
  partidaIdx = cfgPartidaMarcar(FLASH_CFG, 0, PART_INICIO) ? 0 : -1;
  if (partidaIdx == 0 && partida10s && !cfgPartidaMarcar(FLASH_CFG, 0, PART_10S)) partidaIdx = -1;
}

static CfgResultado salvarConfig(bool forcarApagar = false) {
  registrarRodizioPendente();              // 0.6.4: a mudança de duração vai ao log antes do "configuração salva"
  if (!setorConfere()) return CFG_ERRO_LER;
  Config* cfgBuf = (Config*)calloc(1, sizeof(Config));   // só durante a gravação
  if (!cfgBuf) return CFG_SEM_MEMORIA;
  uint32_t salvaAntes = cfgSalvaT;
  cfgSalvaT = agoraParede();
  juntarConfig(cfgBuf->d);
  int8_t slot; bool apagou;
  CfgResultado r = cfgSalvar(FLASH_CFG, *cfgBuf, cfgSeq, slot, apagou, forcarApagar);
  if (apagou) partidaAposApagar();
  if (r == CFG_OK) {
    cfgSeq = cfgBuf->seq; cfgSlot = slot; cfgExiste = true; cfgErro[0] = 0;
    cfgCrcSalvo = crcAtual();
    registrar("configuração salva (gravação %lu, posição %d)%s", (unsigned long)cfgSeq, slot,
              apagou ? "; setor apagado, dados do original regravados" : "");
  } else {
    cfgSalvaT = salvaAntes;
    snprintf_P(cfgErro, sizeof cfgErro, PSTR("%s"), cfgTexto(r));
    registrar("configuração NÃO salva: %s", cfgTexto(r));
  }
  memset(cfgBuf, 0, sizeof(Config));
  free(cfgBuf);
  return r;
}

// Partida: registra no setor (sem apagar) e decide se a senha vai à tela. A senha aparece por 1 min se
// esta partida veio da energia (ligado na tomada) e a anterior não chegou a 10 s (foi desligada logo
// depois de ligar). Reinício pela página, OTA, vigia ou travamento não mostram (motivo diferente).
// Chamada depois de carregarConfig (precisa de cfgExiste para limpar o registro quando ele enche).
static void registrarPartida() {
  if (!setorConfere()) return;
  int16_t livre; uint8_t ant;
  if (!cfgPartidaLer(FLASH_CFG, livre, ant)) { registrar("partidas: erro ao ler a flash"); return; }
  uint32_t mot = ESP.getResetInfoPtr()->reason;
  if ((mot == REASON_DEFAULT_RST || mot == REASON_EXT_SYS_RST) && ant == PART_INICIO) {
    senhaRevelar = true;
    registrar("senha na tela por 1 min (a partida anterior foi desligada antes de 10 s)");
  }
  if (livre < 0) {                         // registro cheio (512 partidas): apaga o setor, preservando tudo
    CfgResultado r = cfgExiste ? salvarConfig(true) : cfgApagarPreservando(FLASH_CFG);
    if (r != CFG_OK) { registrar("partidas: registro cheio, NÃO limpo: %s", cfgTexto(r)); return; }
    registrar("partidas: registro cheio, limpo");
    livre = 0;
  }
  if (cfgPartidaMarcar(FLASH_CFG, livre, PART_INICIO)) partidaIdx = livre;
  else registrar("partidas: erro ao gravar");
}

static void vigiarPartida() {              // aos 10 s: a partida deixa de ser "curta"
  if (partidaIdx < 0 || partida10s || millis() < PARTIDA_CURTA_MS) return;
  partida10s = true;
  if (!cfgPartidaMarcar(FLASH_CFG, partidaIdx, PART_10S)) registrar("partidas: erro ao gravar os 10 s");
}

// 0.6.8: o resultado era ignorado; 0.6.9: o texto da troca de rede diz se salvou
static void salvarConfigP(bool) {
  CfgResultado r = salvarConfig();
  if (r == CFG_OK) return;
  snprintf_P(wifiTesteResultado, sizeof wifiTesteResultado, PSTR("%s conectou, mas NÃO foi salva (%s)"), testeSsid, cfgTexto(r));
  wifiTesteFalhaT = agoraParede();         // 0.8.7: sem isto o status dizia só "conectada pela página"
}

#include "pagina.h"   // gerado por ferramentas/gerar_pagina.py a partir de ferramentas/pagina.html (gzip)

// 0.6.9: pedidos feitos por páginas de outros sites (CSRF). Um site aberto no navegador que já tem a
// senha guardada poderia mandar pedidos ao relógio (até gravar firmware pela /update). O navegador
// informa a origem (Origin) em todo POST: a do relógio é o próprio endereço; o curl não manda nenhuma.
// 0.8.6: por isso TODA rota que muda algo é POST. O Sec-Fetch-Site também viria nos GET, mas os navegadores
// só o mandam para https:// ou localhost, nunca para http://<IP do relógio> (conferido no Chromium): fica
// como reforço, não como proteção. GET só lê.
static bool origemOk() {
  const String& sf = server.header(F("Sec-Fetch-Site"));
  if (sf.length() && sf.equalsIgnoreCase(F("cross-site"))) return false;
  if (server.method() != HTTP_GET) {
    const String& o = server.header(F("Origin"));
    if (o.length() && (!o.startsWith(F("http://")) || strcasecmp(o.c_str() + 7, server.hostHeader().c_str())))
      return false;
  }
  return true;
}

static void recusarOutroSite() {
  webOutroSite++;
  if (!webOutroSiteMs || desde(webOutroSiteMs) > 60000)
    registrar("página: pedido de outro site recusado (%s, origem %.40s)", webRota, server.header(F("Origin")).c_str());
  webOutroSiteMs = millis() | 1;
  server.send_P(403, PSTR("text/plain; charset=utf-8"), PSTR("pedido de outro site recusado"));
}

static bool autorizado(bool sempre = false) {
  memVolta |= MV_WEB;                      // 0.6.4: contexto do registro de mínimo de memória
  webEnvioMs = millis() | 1; webEnvioCortado = false; webEnvioIniciado = false;   // 0.7.5: prazo da resposta
  if (!sempre && ESP.getFreeHeap() < WEB_HEAP_MIN) {   // 0.6.7: sem montar nada, resposta curta
    if (!webRecusaMs || desde(webRecusaMs) > 60000)
      registrarD("página: pedido recusado, pouca memória (%u B livres)", (unsigned)ESP.getFreeHeap());
    webRecusas++; webRecusaT = agoraParede(); webRecusaMs = millis() | 1;
    server.sendHeader(F("Retry-After"), F("1"));
    server.send_P(503, PSTR("text/plain; charset=utf-8"), PSTR("relógio com pouca memória; tente de novo"));
    return false;
  }
  {                                        // 0.6.9: rota desta volta (vai ao log se a volta passar de 3 s)
    HTTPMethod m = server.method();
    snprintf_P(webRota, sizeof webRota, PSTR("%s %s"), m == HTTP_GET ? "GET" : m == HTTP_POST ? "POST" : "?", server.uri().c_str());
  }
  if (!origemOk()) { recusarOutroSite(); return false; }
  if (server.authenticate(ADMIN_USER, senhaWeb)) {
    if (senhaNaoVista) {                   // alguém entrou com a senha nova: a tela volta ao normal
      senhaNaoVista = false;
      redesenhar = true;
      registrar("senha nova usada na página; a tela volta ao normal");
      salvarConfig();
    }
    return true;
  }
  server.requestAuthentication(BASIC_AUTH, FW_NOME);
  return false;
}

// JSON enviado em partes de 256 B (não monta a resposta inteira na memória)
// Só nas respostas em partes (status, log, redes): o prazo curto vale durante elas e o do core volta no
// fim (a gravação de firmware pode vir depois na mesma conexão e lê com o prazo do cliente)
static void webEnviar(const char* p, size_t n) {   // 0.7.5: n == 0 encerra a resposta
  if (webEnvioCortado) return;
  if (!webEnvioIniciado) { webEnvioIniciado = true; server.client().setTimeout(WEB_PARTE_MS); }
  if (n) server.sendContent(p, n); else server.sendContent("");
  if (desde(webEnvioMs) > WEB_ENVIO_MS) {
    webEnvioCortado = true; webCortesEnvio++;
    server.client().abort();               // o navegador refaz na próxima consulta
    return;
  }
  if (!n) server.client().setTimeout(HTTP_MAX_SEND_WAIT);
}

struct EnvioJson {
  char* const b = trabalho;                // fora da pilha (ver "trabalho")
  size_t n = 0;
  bool primeiro = true;
  void bruto(const char* s) {
    while (*s) {
      if (n >= sizeof trabalho) descarregar();
      b[n++] = *s++;
    }
  }
  void descarregar() { if (n) { webEnviar(b, n); n = 0; } }
  void brutoP(PGM_P s) { char c; while ((c = (char)pgm_read_byte(s++))) { if (n >= sizeof trabalho) descarregar(); b[n++] = c; } }
  void chave(PGM_P k) { bruto(primeiro ? "{\"" : ",\""); primeiro = false; brutoP(k); bruto("\":"); }
  void texto(PGM_P k, const char* v) {
    chave(k); bruto("\"");
    char c[2] = {0, 0};
    for (const char* p = v; *p; p++) {
      if (*p == '"' || *p == '\\') bruto("\\");
      c[0] = (uint8_t)*p < 0x20 ? ' ' : *p;
      bruto(c);
    }
    bruto("\"");
  }
  void textoP(PGM_P k, PGM_P v) {         // valor fixo na flash (sem aspas nem barras)
    chave(k); bruto("\""); brutoP(v); bruto("\"");
  }
  void num(PGM_P k, int64_t v) { char t[24]; snprintf_P(t, sizeof t, PSTR("%lld"), (long long)v); chave(k); bruto(t); }
  void fmt(PGM_P k, PGM_P f, ...) {
    static char t[120];                    // 0.5.2: era 80 (o histórico com "volta em N min" era cortado)
    va_list ap; va_start(ap, f); vsnprintf_P(t, sizeof t, f, ap); va_end(ap);
    texto(k, t);
  }
  void fim() { bruto("}"); descarregar(); webEnviar("", 0); }
};

// "364.277" (reais inteiros, com ponto de milhar)
static void milhar(long long v, char* out, size_t n) {
  char t[24]; snprintf_P(t, sizeof t, PSTR("%lld"), v < 0 ? -v : v);
  size_t len = strlen(t), o = 0;
  if (v < 0 && o + 1 < n) out[o++] = '-';
  for (size_t i = 0; i < len && o + 1 < n; i++) {
    if (i && (len - i) % 3 == 0 && o + 1 < n) out[o++] = '.';
    out[o++] = t[i];
  }
  out[o] = 0;
}

// "45 s", "1 min 54 s", "2 h 05 min", "3 d 4 h"
static void duracao(uint32_t s, char* out, size_t n) {
  if (s < 60) snprintf_P(out, n, PSTR("%lu s"), (unsigned long)s);
  else if (s < 3600) snprintf_P(out, n, PSTR("%lu min %lu s"), (unsigned long)(s / 60), (unsigned long)(s % 60));
  else if (s < 86400) snprintf_P(out, n, PSTR("%lu h %02lu min"), (unsigned long)(s / 3600), (unsigned long)(s / 60 % 60));
  else snprintf_P(out, n, PSTR("%lu d %lu h"), (unsigned long)(s / 86400), (unsigned long)(s / 3600 % 24));
}

// Formatos padronizados do Diagnóstico (0.5.2): unidade no valor
// 0.6.0: "812 B", "45,3 KB", "12,4 MB", "1,23 GB" (1 KB = 1024 B)
static void volume(uint64_t v, char* out, size_t n) {
  if (v < 1024) { snprintf_P(out, n, PSTR("%u B"), (unsigned)v); return; }
  if (v < 1048576ULL) { unsigned d = (unsigned)(v * 10 / 1024); snprintf_P(out, n, PSTR("%u,%u KB"), d / 10, d % 10); return; }
  if (v < 1073741824ULL) { unsigned d = (unsigned)(v * 10 / 1048576ULL); snprintf_P(out, n, PSTR("%u,%u MB"), d / 10, d % 10); return; }
  unsigned d = (unsigned)(v * 100 / 1073741824ULL); snprintf_P(out, n, PSTR("%u,%02u GB"), d / 100, d % 100);
}

static void kb(uint32_t bytes, char* out, size_t n) {          // "18,6 KB"
  uint32_t d = (bytes * 10 + 512) / 1024;
  snprintf_P(out, n, PSTR("%lu,%lu KB"), (unsigned long)(d / 10), (unsigned long)(d % 10));
}
static void bytesTxt(uint32_t v, char* out, size_t n) {        // "1.296 B"
  char t[16]; milhar(v, t, sizeof t);
  snprintf_P(out, n, PSTR("%s B"), t);
}

// Tempo legível sem ponto flutuante: "291 µs", "45 ms", "1,80 s" (entrada em µs)
static void tempo(uint32_t us, char* out, size_t n) {
  if (us < 1000) snprintf_P(out, n, PSTR("%lu µs"), (unsigned long)us);
  else if (us < 1000000) snprintf_P(out, n, PSTR("%lu ms"), (unsigned long)((us + 500) / 1000));
  else { uint32_t cs = (us + 5000) / 10000; snprintf_P(out, n, PSTR("%lu,%02lu s"), (unsigned long)(cs / 100), (unsigned long)(cs % 100)); }
}
// "P50 x · P99 y · P99,9 z · máx w" para tempos (escala: 1 = µs, 1000 = ms); percentis em milésimos
template <uint8_t NB> static void jsonTempos(EnvioJson& j, PGM_P k, const Estat<NB>& e, uint32_t escala) {
  if (e.vazio()) { j.textoP(k, PSTR("-")); return; }
  char a[16], b[16], c[16], d[16];
  tempo((uint32_t)e.quantil(500) * escala, a, sizeof a);
  tempo((uint32_t)e.quantil(990) * escala, b, sizeof b);
  tempo((uint32_t)e.quantil(999) * escala, c, sizeof c);
  tempo((uint32_t)e.maxv * escala, d, sizeof d);
  j.fmt(k, PSTR("P50 %s · P99 %s · P99,9 %s · máx %s"), a, b, c, d);
}
// "último x · P50 y · máx z" para tempos (último em µs; escala das amostras: 1 = µs, 1000 = ms)
template <uint8_t NB> static void jsonUltimoP50Max(EnvioJson& j, PGM_P k, const Estat<NB>& e, uint32_t ultimoUs, uint32_t escala) {
  if (e.vazio()) { j.textoP(k, PSTR("-")); return; }
  char a[16], b[16], c[16];
  tempo(ultimoUs, a, sizeof a);
  tempo((uint32_t)e.quantil(500) * escala, b, sizeof b);
  tempo((uint32_t)e.maxv * escala, c, sizeof c);
  j.fmt(k, PSTR("último %s · P50 %s · máx %s"), a, b, c);
}
static void volts(int32_t mv, char* out, size_t n) {   // "3,31"
  int32_t cv = (mv + 5) / 10;
  snprintf_P(out, n, PSTR("%ld,%02ld"), (long)(cv / 100), (long)(cv % 100));
}

// Centésimos de % com sinal: -87 → "-0,87%". 0.8.6: era repetido em cada linha do status
static void pctTexto(double pct, char* out, size_t n) {
  long long v = llround(pct * 100), va = v < 0 ? -v : v;
  snprintf_P(out, n, PSTR("%c%lld,%02lld%%"), v < 0 ? '-' : '+', va / 100, va % 100);
}

static void apiStatus() {
  if (!autorizado()) return;
  server.sendHeader(F("Cache-Control"), F("no-store"));
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "application/json", "");
  EnvioJson j;
  uint32_t agora = millis();
  // Cotação
  // 0.7.7: "cotacao" e "var_dia" são do 1º par da Principal; cada par em uso numa linha (par_d0..2)
  const ParCot& p0 = parCot[princSlot[0]];
  const InfoPar& ipr = p0.info;
  { char l[64]; textoPrincipal(l, sizeof l); j.texto(PSTR("par"), l); }
  if (p0.temDado) {                        // sem printf de ponto flutuante (flash e pilha)
    char p[24]; precoBR(p0.preco, casasPreco(p0.preco), p, sizeof p);
    char v[24]; pctTexto(p0.var24, v, sizeof v);
    j.fmt(PSTR("cotacao"), PSTR("%s · %s%s%s · %s"), ipr.rotulo, ipr.prefixo, ipr.prefixo[0] ? " " : "", p, v);
  } else {
    j.textoP(PSTR("cotacao"), PSTR("aguardando"));
  }
  time_t tAgora = time(nullptr);
  auto hoje = [&](const ParCot& pc) {
    return pc.ab.v > 0 && aberturaDiaT && tAgora > 1700000000 && meiaNoiteLocal((uint32_t)tAgora, FUSO_S) == aberturaDiaT;
  };
  {                                        // 0.7.7: telas (a página monta os controles por estes)
    static char t[48];
    t[0] = 0;
    for (uint8_t i = 0; i < nPrinc; i++) { if (i) strlcat(t, ",", sizeof t); strlcat(t, parSim[princSlot[i]], sizeof t); }
    j.texto(PSTR("princ"), t);
    t[0] = 0;                              // na ordem da tela; o mesmo período com pares na ordem escolhida
    for (uint8_t g = 0; g < nGraf; g++) {
      char x[24]; snprintf_P(x, sizeof x, PSTR("%s%s:%s"), g ? "," : "", PER(graf[g].per).id, parSim[graf[g].par]);
      strlcat(t, x, sizeof t);
    }
    j.texto(PSTR("graf"), t);
    uint8_t uso = paresEmUso(), n = 0;
    static const char CH[MAX_PARES][7] PROGMEM = {"par_d0", "par_d1", "par_d2"};
    for (uint8_t i = 0; i < MAX_PARES; i++) {
      if (!(uso & (1u << i))) continue;
      const ParCot& pc = parCot[i];
      char p[24], c[16], dd[24];
      milhar(pc.cotacoes, c, sizeof c);
      dd[0] = 0;
      if (pc.temDado && varDia && hoje(pc)) {
        strcpy_P(dd, PSTR(" · dia "));
        size_t k = strlen(dd); pctTexto((pc.preco / pc.ab.v - 1.0) * 100, dd + k, sizeof dd - k);
      }
      if (pc.temDado) {
        precoBR(pc.preco, casasPreco(pc.preco), p, sizeof p);
        char v[24]; pctTexto(pc.var24, v, sizeof v);
        j.fmt(CH[n++], PSTR("%s · %s%s%s · %s%s · %s cotações"), pc.info.rotulo, pc.info.prefixo,
              pc.info.prefixo[0] ? " " : "", p, v, dd, c);
      } else j.fmt(CH[n++], PSTR("%s · aguardando"), pc.info.rotulo);
    }
  }
  {                                        // 0.6.5: variação no dia (1º par da Principal)
    if (hoje(p0) && p0.temDado) {
      char a[24]; precoBR(p0.ab.v, casasPreco(p0.ab.v), a, sizeof a);
      char v[24]; pctTexto((p0.preco / p0.ab.v - 1.0) * 100, v, sizeof v);
      j.fmt(PSTR("var_dia"), PSTR("%s (abertura %s%s%s às 00:00)"), v, ipr.prefixo, ipr.prefixo[0] ? " " : "", a);
    } else if (p0.ab.espera) j.textoP(PSTR("var_dia"), PSTR("aguardando a 1ª cotação do dia"));
    else if (varDia && p0.ab.precisa) j.textoP(PSTR("var_dia"), PSTR("buscando a abertura do dia (a tela mostra a de 24 h)"));
    else if (!varDia) j.textoP(PSTR("var_dia"), PSTR("não buscada (Principal com a variação de 24 h)"));
    else j.textoP(PSTR("var_dia"), PSTR("aguardando a hora certa"));
    j.num(PSTR("var_dia_liga"), varDia);
    j.num(PSTR("intercalar"), intercalar);
  }
  j.num(PSTR("idade_s"), temDado ? (agora - ultimoOkMs) / 1000 : 0);
  char d[24];
  if (wsAberto) {
    duracao((agora - wsDesdeMs) / 1000, d, sizeof d);
    static char r[48]; r[0] = 0;           // 0.5.3: numa reserva, quando o preferido volta
    if (wsTesteVolta >= 0) strcpy_P(r, PSTR(" (de volta ao preferido; em teste até 60 s)"));
    else if (servidorWs != wsPref && wsSaiuPrefMs) {
      uint32_t passou = desde(wsSaiuPrefMs);
      if (passou < HIST_VOLTA_MS) snprintf_P(r, sizeof r, PSTR(" (reserva; o preferido volta em %lu min)"), (unsigned long)((HIST_VOLTA_MS - passou) / 60000 + 1));
      else strcpy_P(r, PSTR(" (reserva; o preferido volta na reconexão)"));
    }
    j.fmt(PSTR("ws"), PSTR("conectado a %s há %s%s"), nomeWs(servidorWs), d, r);
  } else {
    int32_t falta = (int32_t)(wsProximaMs - agora) / 1000;
    j.fmt(PSTR("ws"), PSTR("reconectando a %s em %ld s (tentativa %lu)"), nomeWs(servidorWs),
          (long)(falta > 0 ? falta : 0), (unsigned long)wsTentativas);
  }
  if (DIAG) {                             // 0.7.9: Diagnóstico: mensagens, sondas, conexões
  {
    char a[16], b[16], c[16];
    milhar(wsTickers, a, sizeof a); milhar(velasPeloPreco, b, sizeof b); milhar(wsPings, c, sizeof c);
    j.fmt(PSTR("ws_msgs"), PSTR("cotações %s (velas mudadas por elas %s) · pings %s"), a, b, c);
    milhar(wsSondas, a, sizeof a); milhar(wsRespostas, b, sizeof b);
    j.num(PSTR("ws_sonda_s"), wsSondaIntMs / 1000);   // 0.7.7: intervalo da sonda agora (20 a 60 s)
    j.fmt(PSTR("ws_sondas"), PSTR("enviadas %s · respondidas %s"), a, b);
    uint32_t atualS = wsAberto ? (agora - wsDesdeMs) / 1000 : 0;   // a conexão atual também conta
    duracao(atualS > wsMaiorConexaoS ? atualS : wsMaiorConexaoS, d, sizeof d);
    milhar(wsConexoes, a, sizeof a); milhar(wsQuedas, b, sizeof b);
    if (wsQuedas) j.fmt(PSTR("ws_conexoes"), PSTR("%s · quedas %s (última: %s) · maior %s"), a, b, wsMotivoQueda, d);
    else j.fmt(PSTR("ws_conexoes"), PSTR("%s · sem quedas · maior %s"), a, d);
  }
  j.num(PSTR("ws_desc"), wsDescartados);
  }
  if (ultimoErro[0]) j.texto(PSTR("ultimo_erro"), ultimoErro); else j.textoP(PSTR("ultimo_erro"), PSTR("-"));
  // Gráfico
  if (ligaGrafico) {                       // 0.6.5: "1h 20/20 · 6h 24/24 · 1d 24/24"
    static char v[64]; v[0] = 0;
    for (uint8_t g = 0; g < nGraf; g++) {
      char x[20]; snprintf_P(x, sizeof x, PSTR("%s%s %u/%u"), g ? " · " : "", PER(graf[g].per).id, graf[g].n, PER(graf[g].per).n);
      strlcat(v, x, sizeof v);
    }
    j.texto(PSTR("velas"), v);
  } else j.textoP(PSTR("velas"), PSTR("Gráfico desligado: sem velas nem histórico"));
  if (lotePedidos || historicoOk) {        // 0.6.5: último lote do histórico
    j.fmt(PSTR("historico_lote"), PSTR("%u gráfico(s) · %u velas · %u pedido(s)%s"), loteGraficos, loteVelas, lotePedidos,
          loteAbertura ? " (com a abertura do dia)" : "");
  }
  if (DIAG) {                             // 0.7.9: Diagnóstico: abertura do dia
  if (aberturaDiaT) {                      // 0.6.5: de onde veio a abertura do dia
    time_t dd = aberturaDiaT; struct tm lt; localtime_r(&dd, &lt);
    const Abertura& ab0 = parCot[princSlot[0]].ab;   // 0.7.7: do 1º par da Principal
    char q[20]; q[0] = 0; if (ab0.quandoT) textoHora(ab0.quandoT, q, sizeof q);
    PGM_P o = ab0.origem == AB_STREAM ? PSTR("1ª cotação depois de 00:00") : ab0.origem == AB_VELAS ? PSTR("velas carregadas")
            : ab0.origem == AB_HISTORICO ? PSTR("vela de 1 h das 00:00") : PSTR("ainda não conhecida");
    char os[32]; strncpy_P(os, o, sizeof os); os[sizeof os - 1] = 0;
    j.fmt(PSTR("abertura_dia"), PSTR("%02d/%02d · %s%s%s · pedidos %lu, falhas %lu"), lt.tm_mday, lt.tm_mon + 1, os,
          q[0] ? " em " : "", q, (unsigned long)aberturaPedidos, (unsigned long)aberturaFalhas);
  }
  }
  if (!ligaGrafico) {
    j.textoP(PSTR("historico"), PSTR("não buscado (Gráfico desligado)"));
  } else if (precisaHistorico && histFalhasSeguidas) {
    int32_t falta = (int32_t)(proximoHistMs - agora) / 1000;
    j.fmt(PSTR("historico"), PSTR("falhou %u vez(es); nova tentativa em %ld s"), histFalhasSeguidas, (long)(falta > 0 ? falta : 0));
  } else if (precisaHistorico) {
    j.textoP(PSTR("historico"), PSTR("carregando..."));
  } else {
    j.fmt(PSTR("historico"), PSTR("carregado em %s (%lu,%lu s)"), historicoQuando, (unsigned long)(historicoMs / 1000),
          (unsigned long)(historicoMs % 1000 / 100));
  }
  j.num(PSTR("ws_pref"), wsPref);
  j.num(PSTR("hist_pref"), histPref);
  // 0.6.3: em uso e minutos até a volta ao preferido (0 = sem espera), para os menus da página
  j.num(PSTR("ws_uso"), servidorWs);
  j.num(PSTR("ws_volta_min"), servidorWs != wsPref && wsSaiuPrefMs && desde(wsSaiuPrefMs) < HIST_VOLTA_MS
                                ? (HIST_VOLTA_MS - desde(wsSaiuPrefMs)) / 60000 + 1 : 0);
  {
    bool espera = histPrimarioFalhouMs && desde(histPrimarioFalhouMs) < HIST_VOLTA_MS;
    j.num(PSTR("hist_uso"), espera ? hostHist : histPref);   // fora da espera, a próxima busca é pelo preferido
    j.num(PSTR("hist_volta_min"), espera ? (HIST_VOLTA_MS - desde(histPrimarioFalhouMs)) / 60000 + 1 : 0);
  }
  if (DIAG) {                             // 0.7.9: Diagnóstico: histórico
  if (histPrimarioFalhouMs && desde(histPrimarioFalhouMs) < HIST_VOLTA_MS)
    j.fmt(PSTR("historico_det"), PSTR("sucessos %lu · falhas %lu · por %s (%s volta em %lu min)"), (unsigned long)historicoOk,
          (unsigned long)historicoFalha, HOSTS_HIST[hostHist], HOSTS_HIST[histPref],
          (unsigned long)((HIST_VOLTA_MS - (desde(histPrimarioFalhouMs))) / 60000 + 1));
  else j.fmt(PSTR("historico_det"), PSTR("sucessos %lu · falhas %lu · por %s"), (unsigned long)historicoOk, (unsigned long)historicoFalha, HOSTS_HIST[hostHist]);
  }
  j.num(PSTR("dur_principal"), durPrincipalS);
  j.num(PSTR("dur_grafico"), durGraficoS);
  j.num(PSTR("liga_principal"), ligaPrincipal);
  j.num(PSTR("liga_grafico"), ligaGrafico);
  if (DIAG) {                             // 0.7.9: Diagnóstico: TLS
  // TLS
  j.fmt(PSTR("tls_rx"), PSTR("%u KB (+325 B) · %s (%s)"), rxTls / 1024, tlsHost, ipTls);
  notarRegistros();
  if (regMaiorVisto) { char a[16]; bytesTxt(regMaiorVisto, a, sizeof a); j.fmt(PSTR("tls_registro"), PSTR("%s (%s)"), a, regMaiorHost); }
  { char a[16]; milhar(conexoesTls, a, sizeof a); j.texto(PSTR("tls_conexoes"), a); }
  jsonUltimoP50Max(j, PSTR("handshake_ws"), stHandshake, handshakeMs * 1000UL, 1000);
  jsonUltimoP50Max(j, PSTR("handshake_hist"), stHandshakeHist, handshakeHistMs * 1000UL, 1000);
  if (heapAntesTls) {
    char a[16], b[16], c[16]; kb(heapAntesTls, a, sizeof a); kb(heapComTls, b, sizeof b); kb(blocoComTls, c, sizeof c);
    j.fmt(PSTR("heap_tls"), PSTR("%s → %s · maior bloco %s"), a, b, c);
  }
  }
  // DNS
  {
    char r[16], pr[16], nome[16];
    if (dnsRoteador.isSet()) textoIp(dnsRoteador, r, sizeof r); else strcpy_P(r, PSTR("-"));
    textoIp(dnsPrincipal, pr, sizeof pr);
    PGM_P nm = nomeDns(dnsPrincipal);
    if (dnsDhcp || dnsPrincipal == dnsRoteador) strcpy_P(nome, PSTR("DHCP da rede"));
    else if (nm) strcpy_P(nome, nm);           // nomes de até 10 letras
    else strcpy_P(nome, PSTR("escolhido"));
    if (dnsDhcp) j.textoP(PSTR("dns_ip"), PSTR("dhcp")); else j.texto(PSTR("dns_ip"), pr);   // 0.7.6: a lista da página
  if (DIAG) {                             // 0.7.9: Diagnóstico: DNS
    if (dnsDhcp && !dnsRoteador.isSet()) j.textoP(PSTR("dns_servidores"), PSTR("DHCP da rede (ainda sem endereço)"));
    else if (dnsDhcp || dnsPrincipal == dnsRoteador) j.fmt(PSTR("dns_servidores"), PSTR("%s (%s) · sem reserva de outro DNS"), pr, nome);
    else j.fmt(PSTR("dns_servidores"), PSTR("%s (%s) · reserva %s (DHCP da rede)"), pr, nome, r);
    j.fmt(PSTR("dns_consultas"), PSTR("%s %lu · DHCP da rede %lu · último IP %lu · falhas %lu"), nome, (unsigned long)dnsPeloPrincipal,
          (unsigned long)dnsPeloRoteador, (unsigned long)dnsPeloUltimoIp, (unsigned long)dnsFalhas);
    jsonUltimoP50Max(j, PSTR("dns_tempo"), stDns, dnsUltimoMs * 1000UL, 1000);
  }
  }
  // Sistema
  j.textoP(PSTR("versao"), PSTR(FW_NOME " " FW_VERSAO FW_VAR));
  j.num(PSTR("estavel"), ESTAVEL);         // 0.8.0: variante (1 = Estável, 0 = Desenvolvimento)
  j.num(PSTR("uptime"), agora / 1000);
  if (DIAG) {                             // 0.7.9: Diagnóstico: partidas, memória, desempenho, alimentação
  j.num(PSTR("boots"), boots);
  if (motivoUltimo == MR_WEB) j.textoP(PSTR("reset"), PSTR("pedido pela página"));
  else if (motivoUltimo == MR_VIGIA) j.textoP(PSTR("reset"), PSTR("vigia (30 min sem dados)"));
  else if (motivoUltimo == MR_OTA) j.textoP(PSTR("reset"), PSTR("firmware novo gravado pela página"));
  else if (motivoUltimo == MR_GIT_BOTAO) j.textoP(PSTR("reset"), PSTR("atualização pelo GitHub (botão Instalar)"));
  else if (motivoUltimo == MR_GIT_AUTO) j.textoP(PSTR("reset"), PSTR("atualização pelo GitHub (automática)"));
  else j.texto(PSTR("reset"), ESP.getResetReason().c_str());
  j.num(PSTR("reinicios_vigia"), reiniciosVigia);
  {
    char a[16], b[16], c[16];
    kb(ESP.getFreeHeap(), a, sizeof a); kb((uint32_t)stHeap.quantil(500), b, sizeof b); kb(umm_free_heap_size_min(), c, sizeof c);
    char h[20]; horaEvento(heapMinT, heapMinMs, h, sizeof h);
    if (heapMinMs) j.fmt(PSTR("heap_livre"), PSTR("agora %s · P50 %s · mín %s (%s)"), a, b, c, h);
    else j.fmt(PSTR("heap_livre"), PSTR("agora %s · P50 %s · mín %s"), a, b, c);
    // 0.5.3: a leitura de agora (durante a resposta da página) também conta para os extremos, que antes
    // vinham só das amostras de 1 s (aparecia "agora 8% · máx 6%")
    uint32_t bl = ESP.getMaxFreeBlockSize(); uint8_t fr = ESP.getHeapFragmentation();
    if (bl < blocoMin) blocoMin = bl;
    kb(bl, a, sizeof a); kb(blocoMin, b, sizeof b);
    horaEvento(blocoMinT, blocoMinMs, h, sizeof h);
    if (blocoMinMs && blocoMin >= blocoMinVisto) j.fmt(PSTR("heap_bloco"), PSTR("agora %s · menor %s (%s)"), a, b, h);
    else j.fmt(PSTR("heap_bloco"), PSTR("agora %s · menor %s"), a, b);
    if (fr >= fragMax && fr > 0 && (fr > fragMax || !fragMaxMs)) { fragMaxT = agoraParede(); fragMaxMs = millis() | 1; }
    if (fr > fragMax) fragMax = fr;
    horaEvento(fragMaxT, fragMaxMs, h, sizeof h);
    if (fragMaxMs) j.fmt(PSTR("heap_frag"), PSTR("agora %u%% · P50 %ld%% · máx %u%% (%s)"), fr, (long)stFrag.quantil(500), fragMax, h);
    else j.fmt(PSTR("heap_frag"), PSTR("agora %u%% · P50 %ld%% · máx %u%%"), fr, (long)stFrag.quantil(500), fragMax);
    bytesTxt(ESP.getFreeContStack(), a, sizeof a);
    j.texto(PSTR("pilha_livre"), a);
  }
  j.num(PSTR("heap_oom"), umm_get_oom_count());
  {                                        // 0.6.7: proteções da página
    char h[20]; h[0] = 0; if (webRecusaMs) horaEvento(webRecusaT, webRecusaMs, h, sizeof h);
    if (webRecusaMs) j.fmt(PSTR("web_recusa"), PSTR("por memória %lu (última %s) · conexões a mais cortadas %lu · de outro site %lu · envio lento cortado %lu"), (unsigned long)webRecusas, h, (unsigned long)webCortadas, (unsigned long)webOutroSite, (unsigned long)webCortesEnvio);
    else j.fmt(PSTR("web_recusa"), PSTR("por memória 0 · conexões a mais cortadas %lu · de outro site %lu · envio lento cortado %lu"), (unsigned long)webCortadas, (unsigned long)webOutroSite, (unsigned long)webCortesEnvio);
  }
  jsonTempos(j, PSTR("loop"), stLoop, 1);   // mais de 99% das voltas são ociosas: P99,9 mostra as com desenho/rede
  if (loopMaxMs) {                         // 0.6.5: a volta mais longa, com hora e o que ela fez
    char u[16], h[20], c[48]; tempo(loopMaxUs, u, sizeof u); horaEvento(loopMaxT, loopMaxMs, h, sizeof h);
    c[0] = 0;
    if (loopMaxCtx & MV_WEB) strcat_P(c, PSTR(", página"));
    if (loopMaxCtx & MV_HIST) strcat_P(c, PSTR(", histórico"));
    if (loopMaxCtx & MV_WS) strcat_P(c, PSTR(", conexão do WS"));
    if (loopMaxCtx & MV_TELA) strcat_P(c, PSTR(", desenho"));
    if (loopMaxRota[0]) j.fmt(PSTR("loop_max"), PSTR("%s em %s (%s; %s)"), u, h, c[0] ? c + 2 : "só o loop", loopMaxRota);
    else j.fmt(PSTR("loop_max"), PSTR("%s em %s (%s)"), u, h, c[0] ? c + 2 : "só o loop");
  }
  {
    char u[16]; tempo(desenhoUs, u, sizeof u);
    if (stDesenho.vazio()) j.textoP(PSTR("desenho"), PSTR("-"));
    else {
      char a[16], c[16];
      tempo((uint32_t)stDesenho.quantil(500), a, sizeof a); tempo((uint32_t)stDesenho.maxv, c, sizeof c);
      j.fmt(PSTR("desenho"), PSTR("último %s · P50 %s · máx %s"), u, a, c);
    }
  }
  if (stVcc.vazio()) j.textoP(PSTR("vcc"), PSTR("-"));
  else {
    char a[8], b[8], c[8];
    volts(stVcc.quantil(500), a, sizeof a); volts(stVcc.minv, b, sizeof b); volts(stVcc.maxv, c, sizeof c);
    j.fmt(PSTR("vcc"), PSTR("P50 %s V · mín %s V · máx %s V"), a, b, c);
  }
  }
  j.num(PSTR("cpu_mhz"), cpuMhz);
  if (DIAG) j.num(PSTR("cpu_medida"), cpuMedidaMhz());   // 0.7.9: Diagnóstico
  // Rede
  j.textoP(PSTR("wifi"), wifiTestando ? PSTR("testando a nova rede") : modoAP ? PSTR("sem rede: rede de configuração BTC-Clock ligada") :
                   WiFi.status() != WL_CONNECTED ? PSTR("desconectado") :
                   origemWifi == W_CFG ? PSTR("conectado (rede configurada na web)") :
                   origemWifi == W_SDK ? PSTR("conectado (credenciais do SDK)") : PSTR("conectado (EEPROM do original)"));
  if (ssidCfg[0]) j.texto(PSTR("wifi_cfg"), ssidCfg); else j.textoP(PSTR("wifi_cfg"), PSTR("- (usa a do SDK/original)"));
  {                                        // última troca pela página: da sessão, ou a salva
    char t[16]; static char w[96];
    if (wifiTestando) snprintf_P(w, sizeof w, PSTR("%s"), wifiTesteResultado);
    else if (wifiTesteResultado[0] && wifiTesteFalhaT) { textoHora(wifiTesteFalhaT, t, sizeof t); snprintf_P(w, sizeof w, PSTR("%s (%s)"), wifiTesteResultado, t); }
    else if (wifiTesteResultado[0] && !wifiTrocaT) snprintf_P(w, sizeof w, PSTR("%s"), wifiTesteResultado);
    else if (wifiTrocaT && ssidCfg[0]) { textoHora(wifiTrocaT, t, sizeof t); snprintf_P(w, sizeof w, PSTR("%s conectada pela página em %s"), ssidCfg, t); }
    else w[0] = 0;
    j.texto(PSTR("wifi_troca"), w);
  }
  j.texto(PSTR("ssid"), WiFi.SSID().c_str());
  j.texto(PSTR("ip"), WiFi.localIP().toString().c_str());
  j.num(PSTR("rssi"), WiFi.RSSI());
  if (DIAG) {                             // 0.7.9: Diagnóstico: rede
  if (stRssi.vazio()) j.textoP(PSTR("rssi_dist"), PSTR("-"));
  else j.fmt(PSTR("rssi_dist"), PSTR("P50 %ld dBm · pior %ld dBm"), (long)stRssi.quantil(500), (long)stRssi.minv);
  { char d2[24]; duracao(silencioMaxMs / 1000, d2, sizeof d2); j.texto(PSTR("silencio_max"), d2); }
  if (historicoMsMax) { char a[16], b[16]; tempo(historicoMs * 1000, a, sizeof a); tempo(historicoMsMax * 1000, b, sizeof b);
    j.fmt(PSTR("historico_tempo"), PSTR("último %s · máx %s"), a, b); }
  j.num(PSTR("canal"), WiFi.channel());
  {   // 0.6.0: tráfego com a internet feito pelo firmware (Binance por TLS e DNS). Só contadores somados
      // a cada leitura/escrita: sem cabeçalhos TCP/IP (~+10%), sem a página web e o NTP (48 B por hora).
    char a[16], b[16], c[16];
    uint64_t rx = tls.bytesRx + dnsBytesRx, tx = tls.bytesTx + dnsBytesTx;
    uint32_t seg = millis() / 1000;
    volume(rx, a, sizeof a); volume(tx, b, sizeof b);
    if (seg >= 600) { volume(rx * 3600 / seg, c, sizeof c); j.fmt(PSTR("trafego"), PSTR("recebidos %s · enviados %s · média %s/h recebidos"), a, b, c); }
    else j.fmt(PSTR("trafego"), PSTR("recebidos %s · enviados %s"), a, b);
  }
  j.num(PSTR("quedas_wifi"), quedasWifi);
  j.texto(PSTR("mac"), WiFi.macAddress().c_str());
  }
  j.chave("ntp"); j.bruto(ntpOk ? "true" : "false");
  char t[20]; carimbo(t, sizeof t);
  j.texto(PSTR("hora"), t);
  if (DIAG) {                             // 0.7.9: Diagnóstico: NTP
  if (ntpSincronias) {
    char u[24]; duracao((millis() - ntpUltimaMs) / 1000, u, sizeof u);
    j.fmt(PSTR("ntp_det"), PSTR("%lu %s · última há %s"), (unsigned long)ntpSincronias, ntpSincronias == 1 ? "sincronia" : "sincronias", u);
  } else j.textoP(PSTR("ntp_det"), PSTR("ainda não sincronizado"));
  }
  // Flash
  uint32_t livre = ESP.getFreeSketchSpace();
  { char a[16]; bytesTxt(ESP.getSketchSize(), a, sizeof a); j.texto(PSTR("sketch"), a); }   // 0.5.7: sem a linha "Volta à 1.1.8" (Leon)
  { char a[16]; bytesTxt(livre, a, sizeof a); j.texto(PSTR("proxima_max"), a); }
  j.num(PSTR("proxima_max_b"), livre);     // número, para a página /update conferir o arquivo (0.5.3)
  // Tela
  if (protPasso < 0 && telaAtiva == T_GRAFICO)   // 0.6.5: qual gráfico
    j.fmt(PSTR("tela"), PSTR("Gráfico %s %s (%u de %u)"), PER(graf[grafAtivo].per).id, parCot[graf[grafAtivo].par].info.rotulo,
          grafAtivo + 1, nGraf);
  else if (protPasso >= 0) j.textoP(PSTR("tela"), PSTR("proteção de tela (passada de cores)"));
  else j.fmt(PSTR("tela"), PSTR("Principal %s (%u de %u)"), parCot[slotPrincipal()].info.rotulo, princAtivo + 1, nPrinc);
  j.num(PSTR("brilho"), brilho);
  j.num(PSTR("brilho_ef"), brilhoEfetivo());
  if (protLiga) {
    // 0.6.4: arredondado para cima; "0 min" aparecia no último minuto e durante a passada
    int32_t faltaMs = (int32_t)(protProximaMs - millis());
    if (protPasso >= 0) j.textoP(PSTR("protecao"), PSTR("Passada em andamento."));
    else if (faltaMs < 60000) j.textoP(PSTR("protecao"), PSTR("Próxima passada em menos de 1 min."));
    else j.fmt(PSTR("protecao"), PSTR("Próxima passada em %ld min."), (long)((faltaMs + 59999) / 60000));
  } else {
    j.textoP(PSTR("protecao"), PSTR(""));
  }
  j.num(PSTR("prot_liga"), protLiga);
  j.num(PSTR("prot_min"), protMin);
  // 0.7.2: atualização
  {
    j.textoP(PSTR("atu_estado"), atuEstado == AT_EM_DIA ? PSTR("em_dia") : atuEstado == AT_NOVA ? PSTR("nova") :
                                 atuEstado == AT_ERRO ? PSTR("erro") : PSTR("nunca"));
    j.num(PSTR("atu_liga"), atuLiga); j.num(PSTR("atu_auto"), atuAuto); j.num(PSTR("atu_teste"), !ESTAVEL);   // 0.8.0: Desenvolvimento = release "teste"
    j.textoP(PSTR("atu_chave"), PSTR(CHAVE_PUB_ID));   // 0.7.9: a página lia a chave do atu_det (Diagnóstico)
    j.num(PSTR("atu_verificando"), atuPendente || atuVerificando);
    char h[20];
    if (atuUltimaT) { textoHora(atuUltimaT, h, sizeof h); j.texto(PSTR("atu_ultima"), h); }
    if (atuErro[0]) j.texto(PSTR("atu_erro"), atuErro);
    if (atuEstado == AT_NOVA) {
      j.texto(PSTR("atu_versao"), atuM.versao); j.texto(PSTR("atu_notas"), atuM.notas);
      j.num(PSTR("atu_cabe"), atuCabe);   // 0.7.9: sem atu_publicado/atu_tamanho (a página não lia)
    }
    // próxima verificação automática
    uint32_t t = agoraParede();
    if (!atuLiga) j.textoP(PSTR("atu_proxima"), PSTR("desligada"));
    else if (atuPendente || atuVerificando) j.textoP(PSTR("atu_proxima"), PSTR("agora"));
    else if (atuDevida()) j.textoP(PSTR("atu_proxima"), protLiga ? PSTR("na próxima passada da proteção de tela") : PSTR("em até 1 h"));
    else if (atuFalhaMs && desde(atuFalhaMs) < ATU_REPETIR_MS)
      j.fmt(PSTR("atu_proxima"), PSTR("nova tentativa em %lu min"), (unsigned long)((ATU_REPETIR_MS - desde(atuFalhaMs)) / 60000 + 1));
    else if (atuUltimaT && t >= atuUltimaT) {
      // 0.8.3: com a verificação semanal, acima de 48 h o prazo vai em dias
      uint32_t falta = ATU_INTERVALO_S - (t - atuUltimaT);
      unsigned long n = falta > 48UL * 3600 ? (unsigned long)((falta + 43200) / 86400) : (unsigned long)(falta / 3600 + 1);
      const char* u = falta > 48UL * 3600 ? "dias" : "h";
      if (protLiga) j.fmt(PSTR("atu_proxima"), PSTR("em ~%lu %s (na passada da proteção de tela)"), n, u);
      else j.fmt(PSTR("atu_proxima"), PSTR("em ~%lu %s"), n, u);
    }
    else j.textoP(PSTR("atu_proxima"), PSTR("10 min depois de ligar"));
  if (DIAG) {                             // 0.7.9: Diagnóstico: verificações e travamentos
    j.fmt(PSTR("atu_det"), PSTR("%lu verificação(ões) · %lu falha(s) · última em %lu ms (handshake GitHub %lu ms) · chave %s"),
          (unsigned long)atuVezes, (unsigned long)atuFalhas, (unsigned long)atuDurMs, (unsigned long)atuHandshakeMs, CHAVE_PUB_ID);
    j.num(PSTR("travas"), travasSeguidas);
  }
    if (atuInstMsg[0]) j.texto(PSTR("atu_inst"), atuInstMsg);   // 0.7.4: resultado da última instalação
    if (atuAuto && atuEstado == AT_NOVA && atuCabe) {           // 0.7.5
      time_t tt = time(nullptr);
      uint32_t dia = tt > 1700000000 ? (uint32_t)((tt + FUSO_S) / 86400) : 0;
      if (dia && dia == atuAutoDia) j.fmt(PSTR("atu_auto_txt"), PSTR("instalação automática da %s: tentada hoje; de novo amanhã entre 02:00 e 05:00"), atuM.versao);
      else j.fmt(PSTR("atu_auto_txt"), PSTR("instalação automática da %s entre 02:00 e 05:00"), atuM.versao);
    }
  }
  // Configuração salva
  uint32_t ca = crcAtual();
  bool igual = cfgExiste ? ca == cfgCrcSalvo : ca == cfgCrcPadrao;
  if (cfgErro[0]) j.fmt(PSTR("cfg"), PSTR("ERRO: %s"), cfgErro);
  else if (!igual) j.textoP(PSTR("cfg"), PSTR("alterada, NÃO salva (volta ao salvo ao reiniciar)"));
  else if (cfgExiste && cfgSalvaT) { char t[16]; textoHora(cfgSalvaT, t, sizeof t); j.fmt(PSTR("cfg"), PSTR("salva em %s"), t); }
  else if (cfgExiste) j.textoP(PSTR("cfg"), PSTR("salva"));
  else j.textoP(PSTR("cfg"), PSTR("aparelho novo: nada salvo"));
  if (DIAG) {                             // 0.7.9: Diagnóstico: posição da configuração
  if (cfgExiste) j.fmt(PSTR("cfg_det"), PSTR("gravação %lu, posição %d de 12"), (unsigned long)cfgSeq, cfgSlot + 1);
  else j.textoP(PSTR("cfg_det"), PSTR("nenhuma gravação"));
  }
  j.num(PSTR("cfg_igual"), igual);
  j.fim();
}

static void apiLog() {
  if (!autorizado()) return;
  server.sendHeader(F("Cache-Control"), F("no-store"));
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/plain; charset=utf-8", "");
  // 0.6.4: linhas de antes do NTP ("[+5s] …") saem com a hora certa quando ela já é conhecida
  static char lin[180];
  logAnel.percorrerLinhas(lin, sizeof lin, [](char* p, size_t k) {
    uint32_t ag = agoraParede();
    if (ag && k > 4 && p[0] == '[' && p[1] == '+') {
      uint32_t seg = 0; size_t i = 2;
      while (i < k && p[i] >= '0' && p[i] <= '9') seg = seg * 10 + (p[i++] - '0');
      uint32_t ligadoS = millis() / 1000;
      if (i > 2 && i + 1 < k && p[i] == 's' && p[i + 1] == ']' && seg <= ligadoS) {
        time_t t = ag - (ligadoS - seg); struct tm lt; localtime_r(&t, &lt);
        char c[24];
        int m = snprintf_P(c, sizeof c, PSTR("[%02d/%02d %02d:%02d:%02d]"), lt.tm_mday, lt.tm_mon + 1, lt.tm_hour,
                           lt.tm_min, lt.tm_sec);
        webEnviar(c, m);
        p += i + 2; k -= i + 2;
      }
    }
    webEnviar(p, k);
  });
  webEnviar("", 0);
}

#define responder(cod, txt) server.send_P(cod, PSTR("text/plain; charset=utf-8"), PSTR(txt))

static void apiBrilho() {
  if (!autorizado()) return;
  long v = server.arg(F("val")).toInt();
  if (v < 1 || v > 100) { responder(400, "val: 1 a 100"); return; }
  aplicarBrilho((int)v);
  responder(200, "ok");
}

static uint32_t rodizioLogMs = 0;          // 0.6.0: duração mudada, ainda não registrada
static void registrarRodizio() {
  rodizioLogMs = 0;
  registrarD("rodízio: Principal %s %u s%s, Gráficos %s %u s cada", ligaPrincipal ? "ligada" : "desligada", durPrincipalS,
            intercalar ? " (entre cada gráfico)" : "", ligaGrafico ? "ligados" : "desligados", durGraficoS);
}
static void registrarRodizioPendente() { if (rodizioLogMs) registrarRodizio(); }

static void apiRodizio() {
  if (!autorizado()) return;
  // principal e grafico: duração (1–3600 s); lp e lg: tela ligada (1) ou desligada (0).
  // Desligar não apaga a duração. Pelo menos uma das duas fica ligada.
  long a = server.hasArg(F("principal")) ? server.arg(F("principal")).toInt() : durPrincipalS;
  long b = server.hasArg(F("grafico")) ? server.arg(F("grafico")).toInt() : durGraficoS;
  bool lp = server.hasArg(F("lp")) ? server.arg(F("lp")) != "0" : ligaPrincipal;
  bool lg = server.hasArg(F("lg")) ? server.arg(F("lg")) != "0" : ligaGrafico;
  bool it = server.hasArg(F("int")) ? server.arg(F("int")) != "0" : intercalar;   // 0.6.5
  bool vd = server.hasArg(F("vd")) ? server.arg(F("vd")) != "0" : varDia;
  if (a < 1 || a > 3600 || b < 1 || b > 3600) { responder(400, "principal e grafico: 1 a 3600 s"); return; }
  if (!lp && !lg) { responder(400, "deixe pelo menos uma tela ligada"); return; }
  bool mudouTela = lp != ligaPrincipal || lg != ligaGrafico || it != intercalar;
  if (vd != varDia) { escolherVarDia(vd); registrarD("Principal: variação %s", vd ? "no dia (desde 00:00)" : "de 24 h"); }
  intercalar = it;
  durPrincipalS = (uint16_t)a;
  durGraficoS = (uint16_t)b;
  ligaPrincipal = lp;
  if (lg && !ligaGrafico) { marcarHistorico(); histFalhasSeguidas = 0; proximoHistMs = millis(); chaveGrafico[0] = 0; }
  ligaGrafico = lg;                        // o WebSocket se ajusta sozinho (vigiarWs: "telas mudaram")
  if (mudouTela) passoRodizio = 0xFF;      // 0.6.5: recomeça a sequência
  trocaTelaMs = millis();
  redesenhar = true;
  // 0.6.0: ligar/desligar uma tela vai ao log na hora; mudança só de duração vai uma vez, 3 s depois da
  // última (cada clique na seta do campo era uma linha: o log enchia de "rodízio:" repetidos)
  if (mudouTela) registrarRodizio();
  else rodizioLogMs = millis() | 1;
  responder(200, "ok");
}

// --- fase 4: salvar, padrão, senha, Wi-Fi, proteção de tela ---
static void apiSalvar() {
  if (!autorizado()) return;
  registrar("Salvar pedido pela página (%s)", server.client().remoteIP().toString().c_str());   // 0.6.9
  // 0.8.6: nada mudou desde a última gravação: não gasta uma posição da flash
  if (cfgExiste && !cfgErro[0] && crcAtual() == cfgCrcSalvo) {
    registrar("configuração já estava salva: nada gravado");   // 0.8.7
    responder(200, "já estava salva");
    return;
  }
  CfgResultado r = salvarConfig();
  if (r == CFG_OK) responder(200, "salva");
  else server.send(500, F("text/plain; charset=utf-8"), cfgTexto(r));
}

static void apiPadrao() {
  if (!autorizado()) return;
  if (wifiTestando) { responder(409, "há uma troca de rede em teste (até 25 s); tente de novo depois"); return; }   // 0.6.9
  registrar("Restaurar padrão pedido pela página (%s)", server.client().remoteIP().toString().c_str());
  CfgResultado r = setorConfere() ? cfgApagarTudo(FLASH_CFG) : CFG_ERRO_LER;
  if (r != CFG_OK) { server.send(500, F("text/plain; charset=utf-8"), cfgTexto(r)); return; }
  partidaAposApagar();                     // 0.6.9: o registro de partidas zerou junto
  ConfigDados p; padraoConfig(p);
  aplicarConfig(p, false);                 // gera a senha aleatória nova (senhaNaoVista: também na tela)
  cfgExiste = false; cfgSeq = 0; cfgSlot = -1; cfgCrcSalvo = 0; wifiTesteResultado[0] = 0;
  atuSalvoT = 0; memset(atuSalvoVer, 0, 3);   // 0.8.3: apagados junto (a RTC continua valendo até faltar energia)
  registrar("configuração de fábrica restaurada (senha nova aleatória; Wi-Fi do SDK/original)");
  r = salvarConfig();                      // a senha nova precisa sobreviver ao reinício
  if (modoAP) apReconfigurarEm = millis() + 1500;
  if (r == CFG_OK) server.send(200, F("text/plain; charset=utf-8"), senhaWeb);   // a página mostra para guardar
  else {                                   // 0.6.9: antes dizia que deu certo mesmo sem salvar
    snprintf_P(trabalho, sizeof trabalho, PSTR("padrão aplicado, mas NÃO salvo (%s). Senha até reiniciar: %s. "
               "Depois de reiniciar, uma senha nova aparece na tela do relógio."), cfgTexto(r), senhaWeb);
    server.send(500, F("text/plain; charset=utf-8"), trabalho);
  }
}

static void apiSenha() {
  if (!autorizado()) return;
  if (server.hasArg(F("gerar"))) {            // senha aleatória nova: devolvida para a página mostrar
    // 0.6.9: só vale se for salva. Antes, com a gravação falhando, a senha nova ficava valendo até
    // reiniciar sem ser mostrada a ninguém (a página recebia só o erro): ninguém conseguia entrar.
    char antes[sizeof senhaWeb]; bool naoVistaAntes = senhaNaoVista;
    strlcpy(antes, senhaWeb, sizeof antes);
    gerarSenha(senhaWeb);
    senhaNaoVista = false;                 // quem pediu está vendo na página
    CfgResultado r = salvarConfig();
    if (r == CFG_OK) {
      registrar("senha aleatória nova gerada pela página");
      if (modoAP) apReconfigurarEm = millis() + 1500;
      server.send(200, F("text/plain; charset=utf-8"), senhaWeb);
    } else {
      strlcpy(senhaWeb, antes, sizeof senhaWeb); senhaNaoVista = naoVistaAntes;
      registrar("senha aleatória NÃO trocada: %s", cfgTexto(r));
      snprintf_P(trabalho, sizeof trabalho, PSTR("senha NÃO trocada (%s); continua a atual"), cfgTexto(r));
      server.send(500, F("text/plain; charset=utf-8"), trabalho);
    }
    memset(antes, 0, sizeof antes);
    return;
  }
  String n = server.arg(F("nova")), c = server.arg(F("confirma"));
  if (n != c) { responder(400, "as duas senhas não conferem"); return; }
  if (!senhaValida(n.c_str())) { responder(400, "senha: 8 a 32 caracteres visíveis, sem espaço"); return; }
  if (!senhaCabeNaTela(n.c_str())) { responder(400, "senha larga demais para aparecer inteira na tela do relógio; use menos caracteres"); return; }
  strlcpy(senhaWeb, n.c_str(), sizeof senhaWeb);
  senhaNaoVista = false;
  registrar("senha da web, da OTA e da rede BTC-Clock trocada");
  CfgResultado r = salvarConfig();
  if (modoAP) apReconfigurarEm = millis() + 1500;
  if (r == CFG_OK) responder(200, "senha trocada e salva");
  else server.send(500, F("text/plain; charset=utf-8"), F("senha trocada, mas NÃO salva (volta a anterior ao reiniciar)"));
}

static void jsonEsc(char* d, size_t n, const char* s) {
  size_t i = 0;
  for (; *s && i + 2 < n; s++) {
    if (*s == '"' || *s == '\\') d[i++] = '\\';
    d[i++] = (uint8_t)*s < 0x20 ? ' ' : *s;
  }
  d[i] = 0;
}

static void apiRedes() {                  // procura redes (~2 s; a cotação espera)
  if (!autorizado()) return;
  int n = WiFi.scanNetworks(false, false);
  server.sendHeader(F("Cache-Control"), F("no-store"));
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, F("application/json"), "");
  webEnviar("[", 1);
  for (int i = 0, k = 0; i < n && k < 20; i++) {
    if (!WiFi.SSID(i).length()) continue;
    char e[70]; jsonEsc(e, sizeof e, WiFi.SSID(i).c_str());
    int m = snprintf_P(trabalho, sizeof trabalho, PSTR("%s{\"ssid\":\"%s\",\"rssi\":%d,\"canal\":%d,\"aberta\":%s}"),
                       k ? "," : "", e, WiFi.RSSI(i), WiFi.channel(i),
                       WiFi.encryptionType(i) == ENC_TYPE_NONE ? "true" : "false");
    webEnviar(trabalho, m);
    k++;
  }
  webEnviar("]", 1);
  webEnviar("", 0);
  WiFi.scanDelete();
}

static void apiWifi() {
  if (!autorizado()) return;
  String ss = server.arg(F("ssid")), sp = server.arg(F("senha"));
  if (wifiTestando) { responder(409, "já há uma troca de rede em teste (até 25 s)"); return; }   // 0.6.9: antes de esquecer também
  if (!ss.length()) {                      // esquecer a rede configurada
    ssidCfg[0] = passCfg[0] = 0;
    wifiTrocaT = 0;
    wifiTesteResultado[0] = 0;
    registrar("Wi-Fi: rede configurada esquecida (vale a do SDK/original)");
    CfgResultado r = salvarConfig();
    if (r == CFG_OK) responder(200, "rede esquecida; vale a do SDK/original na próxima conexão");
    else server.send(500, F("text/plain; charset=utf-8"), cfgTexto(r));
    return;
  }
  if (ss.length() > 32 || (sp.length() && (sp.length() < 8 || sp.length() > 64))) {
    responder(400, "SSID até 32 caracteres; senha vazia (rede aberta) ou de 8 a 64");
    return;
  }
  strlcpy(testeSsid, ss.c_str(), sizeof testeSsid);
  strlcpy(testePass, sp.c_str(), sizeof testePass);
  wifiTestando = true;
  wifiTesteDesdeMs = millis();
  snprintf_P(wifiTesteResultado, sizeof wifiTesteResultado, PSTR("testando %s..."), testeSsid);
  registrarD("Wi-Fi: testando a rede %s (até 25 s)", testeSsid);
  responder(200, "testando a nova rede por até 25 s; se não conectar, volta à anterior");
  server.client().flush();
  delay(50);                               // a resposta sai antes de a conexão cair
  iniciarEstacao(testeSsid, testePass);
}

static void apiProtecao() {
  if (!autorizado()) return;
  if (server.hasArg(F("testar"))) {
    if (protPasso < 0) iniciarProtecao();
    responder(200, "passada iniciada");
    return;
  }
  long m = server.hasArg(F("min")) ? server.arg(F("min")).toInt() : protMin;
  if (m < 1 || m > 1440) { responder(400, "min: 1 a 1440"); return; }
  protLiga = server.hasArg(F("liga")) ? server.arg(F("liga")) != "0" : protLiga;
  protMin = (uint16_t)m;
  agendarProtecao();
  registrarD("proteção de tela: %s, a cada %ld min", protLiga ? "ligada" : "desligada", m);
  responder(200, "ok");
}

static void apiInstalar() {                // 0.7.4: POST; 0.7.9: variante=1 troca de variante (a mesma versão ou mais nova)
  if (!autorizado()) return;
  if (server.hasArg(F("variante"))) {       // 0.8.0: só Desenvolvimento → Estável; a volta é manual (/update)
    if (ESTAVEL) { responder(409, "na Estável a volta ao Desenvolvimento é manual: grave o BTC_Clock_x.y.z_dev.bin pela página Atualizar firmware"); return; }
    if (WiFi.status() != WL_CONNECTED || modoAP || wifiTestando) { responder(409, "sem Wi-Fi"); return; }
    atuInstalarVar = true;
    registrar("atualização: passagem à Estável pedida pela página (%s)", server.client().remoteIP().toString().c_str());
    responder(200, "reiniciando para instalar a Estável");
    reiniciarEm = 0;
    atuInstalarEm = millis() | 1;
    return;
  }
  if (atuEstado != AT_NOVA) { responder(409, "nenhuma versão nova detectada: verifique antes"); return; }
  if (!atuCabe) { responder(409, "maior que o espaço da OTA: grave antes o Atualizador"); return; }
  if (WiFi.status() != WL_CONNECTED || modoAP || wifiTestando) { responder(409, "sem Wi-Fi"); return; }
  registrar("atualização: instalação pedida pela página (%s)", server.client().remoteIP().toString().c_str());
  responder(200, "reiniciando para instalar");
  reiniciarEm = 0;
  atuInstalarEm = millis() | 1;            // depois de a resposta sair
}

// 0.7.2: atualização pelo GitHub: verificar=1, liga=0|1 ou auto=0|1 (0.8.0: sem canal, que é a variante)
static void apiAtualizacao() {
  if (!autorizado()) return;
  if (server.hasArg(F("verificar"))) {
    if (atuPendente || atuVerificando) { responder(200, "verificação já em andamento"); return; }
    if (WiFi.status() != WL_CONNECTED || modoAP) { responder(409, "sem Wi-Fi: não dá para verificar agora"); return; }
    atuPendente = atuManual = true; atuSorteioMs = 0;
    registrarD("atualização: verificação pedida pela página (%s)", server.client().remoteIP().toString().c_str());
    responder(200, "verificando…");
    return;
  }
  if (server.hasArg(F("liga"))) {
    atuLiga = server.arg(F("liga")) != "0";
    registrarD("atualização: verificação semanal %s", atuLiga ? "ligada" : "DESLIGADA");
  }
  if (server.hasArg(F("auto"))) {
    atuAuto = server.arg(F("auto")) != "0";
    registrarD("atualização: automática %s", atuAuto ? "ligada (versão nova instalada entre 02:00 e 05:00)" : "desligada");
  }
  responder(200, "ok");
}

// CPU 80/160 MHz (configuração): vale na hora; continua depois de reiniciar só se salvar.
// Zera os máximos e reconecta o WebSocket para medir o handshake na frequência nova.
static void apiCpu() {
  if (!autorizado()) return;
  long m = server.arg(F("mhz")).toInt();
  if (m != 80 && m != 160) { responder(400, "mhz: 80 ou 160"); return; }
  cpuMhz = (uint8_t)m;
  preloop_update_frequency();
  aplicarBrilho(brilho);                   // limite de 50% a 160 MHz
  stLoop.zerar(); stDesenho.zerar(); stHandshake.zerar(); stHandshakeHist.zerar(); loopUltimo = 0;   // desempenho: medir na frequência nova
  registrarD("CPU: %u MHz (medida %u MHz)", cpuMhz, cpuMedidaMhz());
  if (wsAberto) quedaWs(PSTR("troca da CPU"), QuedaWs::PEDIDA);
  wsTentativas = 0;
  wsProximaMs = millis();
  redesenhar = true;
  responder(200, "ok");
}

// 0.5.3: servidores preferidos (vale na hora; continua depois de reiniciar só se salvar)
static void apiServidores() {
  if (!autorizado()) return;
  long w = server.hasArg(F("ws")) ? server.arg(F("ws")).toInt() : wsPref;
  long h = server.hasArg(F("hist")) ? server.arg(F("hist")).toInt() : histPref;
  if (w < 0 || w >= (long)N_WS || h < 0 || h >= (long)N_HIST) { responder(400, "servidor inválido"); return; }
  escolherServidores((uint8_t)w, (uint8_t)h, false);
  redesenhar = true;
  responder(200, "ok");
}

// 0.7.7: telas. Cada rota leva a lista inteira (a página manda o estado de uma vez):
//   /api/principal?pares=BTCBRL,ETHBRL           (1 a 3, sem repetir)
//   /api/graficos?g=1d:BTCBRL,1d:ETHBRL,7d:XRPBRL (1 a 3; o mesmo período com o mesmo par é recusado)
// A página confere os símbolos na Binance antes (exchangeInfo, pelo navegador); aqui, o formato e o limite
// de MAX_PARES pares diferentes somando a Principal e os gráficos.
// Monta a tabela nova: símbolos que continuam ficam na mesma posição (cotação e velas preservadas); os
// novos ocupam posições que saíram de uso. false = mais de MAX_PARES diferentes.
static bool novaTabela(const char (*p)[TAM_SIMBOLO], uint8_t nP, const char (*g)[TAM_SIMBOLO], uint8_t nG,
                       char (*sims)[TAM_SIMBOLO], uint8_t* pS, uint8_t* gS) {
  const char* quer[2 * MAX_PARES]; uint8_t nq = 0;
  for (uint8_t i = 0; i < nP + nG; i++) {
    const char* x = i < nP ? p[i] : g[i - nP];
    bool rep = false; for (uint8_t k = 0; k < nq; k++) if (!strcmp(quer[k], x)) rep = true;
    if (!rep) quer[nq++] = x;
  }
  if (nq > MAX_PARES) return false;
  bool fica[MAX_PARES] = {false};
  for (uint8_t i = 0; i < MAX_PARES; i++) {
    memcpy(sims[i], parSim[i], TAM_SIMBOLO);
    for (uint8_t k = 0; k < nq; k++) if (!strcmp(parSim[i], quer[k])) fica[i] = true;
  }
  for (uint8_t k = 0; k < nq; k++) {
    bool tem = false; for (uint8_t i = 0; i < MAX_PARES; i++) if (fica[i] && !strcmp(sims[i], quer[k])) tem = true;
    if (tem) continue;
    for (uint8_t i = 0; i < MAX_PARES; i++) if (!fica[i]) { strlcpy(sims[i], quer[k], TAM_SIMBOLO); fica[i] = true; break; }
  }
  auto pos = [&](const char* x) { for (uint8_t i = 0; i < MAX_PARES; i++) if (!strcmp(sims[i], x)) return i; return (uint8_t)0; };
  for (uint8_t i = 0; i < nP; i++) pS[i] = pos(p[i]);
  for (uint8_t i = 0; i < nG; i++) gS[i] = pos(g[i]);
  return true;
}

// Lê "a,b,c" (até max itens) com um tratador por item; false = erro já respondido
template <typename F> static bool lerLista(const String& v, uint8_t max, uint8_t& n, F item) {
  n = 0;
  int ini = 0;
  while (ini <= (int)v.length()) {
    int fim = v.indexOf(',', ini); if (fim < 0) fim = v.length();
    String x = v.substring(ini, fim); x.trim();
    if (x.length()) {
      if (n >= max) { responder(400, "no máximo 3 itens"); return false; }
      if (!item(x, n)) return false;
      n++;
    }
    ini = fim + 1;
  }
  if (!n) { responder(400, "escolha pelo menos 1"); return false; }
  return true;
}

static bool lerSimbolo(const String& x, char* sim) {
  if (x.length() >= TAM_SIMBOLO || !normalizarSimbolo(x.c_str(), sim)) { responder(400, "símbolo inválido (ex.: XRPBRL)"); return false; }
  return true;
}

static void apiPrincipal() {
  if (!autorizado()) return;
  char p[MAX_PARES][TAM_SIMBOLO]; uint8_t nP;
  bool ok = lerLista(server.arg(F("pares")), MAX_PARES, nP, [&](const String& x, uint8_t i) {
    if (!lerSimbolo(x, p[i])) return false;
    for (uint8_t k = 0; k < i; k++) if (!strcmp(p[k], p[i])) { responder(409, "par repetido na Principal"); return false; }
    return true;
  });
  if (!ok) return;
  char g[MAX_GRAF][TAM_SIMBOLO]; uint8_t gPer[MAX_GRAF], gS[MAX_GRAF], pS[MAX_PARES];
  for (uint8_t k = 0; k < nGraf; k++) { memcpy(g[k], parSim[graf[k].par], TAM_SIMBOLO); gPer[k] = graf[k].per; }
  char sims[MAX_PARES][TAM_SIMBOLO];
  if (!novaTabela(p, nP, g, nGraf, sims, pS, gS)) {
    responder(409, "no máximo 3 pares diferentes ao mesmo tempo (somando a Principal e os gráficos)"); return;
  }
  aplicarTelas(sims, nP, pS, nGraf, gPer, gS, false);
  responder(200, "ok");
}

static void apiGraficos() {
  if (!autorizado()) return;
  char g[MAX_GRAF][TAM_SIMBOLO]; uint8_t gPer[MAX_GRAF], nG;
  bool ok = lerLista(server.arg(F("g")), MAX_GRAF, nG, [&](const String& x, uint8_t i) {
    int c = x.indexOf(':');
    String id = c > 0 ? x.substring(0, c) : String();
    uint8_t per = 0;
    while (per < N_PERIODOS && id != PER(per).id) per++;
    if (per == N_PERIODOS) { responder(400, "período desconhecido (1h, 2h, 4h, 6h, 12h, 1d, 3d, 7d)"); return false; }
    if (!lerSimbolo(x.substring(c + 1), g[i])) return false;
    gPer[i] = per;
    for (uint8_t k = 0; k < i; k++)
      if (gPer[k] == per && !strcmp(g[k], g[i])) { responder(409, "gráfico repetido (mesmo período e mesmo par)"); return false; }
    return true;
  });
  if (!ok) return;
  char p[MAX_PARES][TAM_SIMBOLO]; uint8_t pS[MAX_PARES], gS[MAX_GRAF];
  for (uint8_t k = 0; k < nPrinc; k++) memcpy(p[k], parSim[princSlot[k]], TAM_SIMBOLO);
  char sims[MAX_PARES][TAM_SIMBOLO];
  if (!novaTabela(p, nPrinc, g, nG, sims, pS, gS)) {
    responder(409, "no máximo 3 pares diferentes ao mesmo tempo (somando a Principal e os gráficos)"); return;
  }
  aplicarTelas(sims, nPrinc, pS, nG, gPer, gS, false);
  responder(200, "ok");
}

// 0.5.3: DNS principal. Vazio = padrão (9.9.9.9). Antes de aplicar, uma consulta de teste por ele;
// se não responder, fica o anterior (um DNS mudo custaria 1,5 s em cada conexão).
// 0.7.6: ip=dhcp = o DNS do DHCP da rede (acompanha a rede em que o relógio estiver).
static void apiDns() {
  if (!autorizado()) return;
  String v = server.arg(F("ip")); v.trim();
  IPAddress novo = DNS_QUAD9;
  bool dh = v == F("dhcp");
  if (dh) {
    if (!dnsRoteador.isSet()) { responder(409, "o DHCP da rede ainda não informou um DNS"); return; }
    novo = dnsRoteador;
  } else if (v.length() && (!novo.fromString(v) || !dnsUtil(novo))) { responder(400, "IP inválido (ex.: 9.9.9.9)"); return; }
  if (WiFi.status() != WL_CONNECTED) { responder(409, "sem Wi-Fi: não dá para testar o DNS agora"); return; }
  IPAddress r;
  uint32_t t0 = millis();
  bool ok = consultarDns(novo, HOSTS_HIST[0], r);
  uint32_t ms = millis() - t0;
  char a[16], b[16], m[120];
  textoIp(novo, a, sizeof a);
  if (!ok) {
    registrarD("DNS: %s não respondeu ao teste; mantido o anterior", a);
    snprintf_P(m, sizeof m, PSTR("%s não respondeu em %u,%u s: mantido o anterior"), a, DNS_PRAZO_MS / 1000, DNS_PRAZO_MS % 1000 / 100);
    server.send(502, F("text/plain; charset=utf-8"), m);
    return;
  }
  textoIp(r, b, sizeof b);
  dnsPrincipal = novo;
  dnsDhcp = dh;
  ajustarServidoresDns(true);
  registrarD("DNS: principal %s (teste: %s em %lu ms)", a, b, (unsigned long)ms);
  snprintf_P(m, sizeof m, PSTR("%s respondeu em %lu ms (%s = %s); em uso"), a, (unsigned long)ms, HOSTS_HIST[0], b);
  server.send(200, F("text/plain; charset=utf-8"), m);
}

// 0.6.9: gravação de firmware pela página, no lugar da ESP8266HTTPUpdateServer. Igual à da biblioteca
// (multipart, campo do arquivo, Update.begin com o espaço livre), mais a recusa de pedidos de outro site e
// sem o "Access-Control-Allow-Origin: *" que ela mandava. A senha e a origem são conferidas no começo do
// envio (os cabeçalhos já chegaram); sem elas nada é gravado.
static bool otaOk = false, otaOutroSite = false;
static char otaErro[64];
// 0.7.0: o mesmo firmware não é gravado de novo. Cada pedaço é comparado com a flash do firmware atual;
// se o arquivo inteiro for igual (mesmo tamanho e mesmos bytes), a gravação é descartada no fim.
static bool otaIgual = false, otaJaInstalado = false;
static uint32_t otaRecebido = 0;

static void otaDados() {
  HTTPUpload& u = server.upload();
  if (u.status == UPLOAD_FILE_START) {
    memVolta |= MV_WEB; strcpy_P(webRota, PSTR("POST /update"));
    otaErro[0] = 0; otaIgual = true; otaJaInstalado = false; otaRecebido = 0;
    otaOutroSite = !origemOk();
    otaOk = !otaOutroSite && server.authenticate(ADMIN_USER, senhaWeb);
    if (!otaOk) return;
    registrar("OTA: recebendo %.40s", u.filename.c_str());
    uint32_t max = (ESP.getFreeSketchSpace() - 0x1000) & 0xFFFFF000;
    if (!Update.begin(max, U_FLASH)) strlcpy(otaErro, Update.getErrorString().c_str(), sizeof otaErro);
  } else if (!otaOk || otaErro[0]) {
    // 0.8.6: também no fim normal do envio: sem o end(), o Updater seguia "em uso" e recusava a gravação
    // seguinte até reiniciar
    if (otaOk && (u.status == UPLOAD_FILE_ABORTED || u.status == UPLOAD_FILE_END)) Update.end();
  } else if (u.status == UPLOAD_FILE_WRITE) {
    for (size_t i = 0; otaIgual && i < u.currentSize; i += 64) {
      uint8_t f[64]; size_t m = u.currentSize - i < 64 ? u.currentSize - i : 64;
      otaIgual = ESP.flashRead(otaRecebido + i, f, m) && !memcmp(f, u.buf + i, m);
    }
    otaRecebido += u.currentSize;
    if (Update.write(u.buf, u.currentSize) != u.currentSize) strlcpy(otaErro, Update.getErrorString().c_str(), sizeof otaErro);
  } else if (u.status == UPLOAD_FILE_END) {
    if (otaIgual && otaRecebido == ESP.getSketchSize()) {
      Update.end();                        // sem "true": incompleto, descartado (o firmware atual continua)
      otaJaInstalado = true;
      strcpy_P(otaErro, PSTR("este firmware já está instalado (arquivo idêntico)"));
    } else if (!Update.end(true)) strlcpy(otaErro, Update.getErrorString().c_str(), sizeof otaErro);
  } else if (u.status == UPLOAD_FILE_ABORTED) {
    Update.end();
    strcpy_P(otaErro, PSTR("envio interrompido"));
  }
  esp_yield();
}

static void otaFim() {
  memVolta |= MV_WEB;
  if (otaOutroSite) { recusarOutroSite(); return; }
  if (!otaOk) { server.requestAuthentication(BASIC_AUTH, FW_NOME); return; }
  if (otaErro[0] || Update.hasError()) {
    if (!otaErro[0]) strcpy_P(otaErro, PSTR("erro na gravação"));
    registrar("OTA: não gravado (%s); o firmware atual continua", otaErro);
    snprintf_P(trabalho, sizeof trabalho, PSTR("Nada foi gravado: %s. O firmware atual continua."), otaErro);
    server.send(otaJaInstalado ? 409 : 500, F("text/plain; charset=utf-8"), trabalho);
    return;
  }
  registrar("OTA: firmware novo gravado; reiniciando");
  atuInstMsg[0] = ATU_MSG_PAGINA;          // 0.8.2: completada na próxima partida
  strlcpy(atuInstMsg + 1, FW_VERSAO FW_VAR, sizeof atuInstMsg - 1);
  atuGuardarMsg();
  server.client().setNoDelay(true);
  server.send_P(200, PSTR("text/html; charset=utf-8"),
                PSTR("<meta http-equiv=\"refresh\" content=\"15;URL=/\">Gravado. Reiniciando..."));
  delay(100);
  server.client().stop();
  reiniciarPor(MR_OTA);
}

static void apiReiniciar() {
  if (!autorizado(true)) return;
  responder(200, "reiniciando");
  registrar("reinício pedido pela web");
  reiniciarEm = millis() + 500;
}

// 0.8.6: X-Frame-Options: outro site não pode abrir a página dentro da dele (cliques enganados)
static void cabecalhoPagina() {
  server.sendHeader(F("Cache-Control"), F("no-store"));
  server.sendHeader(F("X-Frame-Options"), F("DENY"));
}
static void enviarPaginaGz(const uint8_t* gz, size_t n) {
  cabecalhoPagina();
  server.sendHeader(F("Content-Encoding"), F("gzip"));
  server.send_P(200, "text/html; charset=utf-8", (PGM_P)gz, n);
}

// Comum à partida normal e ao modo seguro: log, reinício, gravação de firmware e conferência da origem
static void rotasComuns() {
  server.on(F("/api/log"), HTTP_GET, apiLog);
  server.on(F("/api/reiniciar"), HTTP_POST, apiReiniciar);
  server.on(F("/update"), HTTP_GET, []() {
    if (!autorizado(true)) return;
    enviarPaginaGz(PAGINA_OTA_GZ, sizeof PAGINA_OTA_GZ);
  });
  server.on(F("/update"), HTTP_POST, otaFim, otaDados);   // 0.6.9: OTA própria (ver otaDados)
  server.collectHeaders("Origin", "Sec-Fetch-Site");    // 0.6.9: origemOk()
}

static void apiZerar();
static void iniciarWeb() {
  server.on(F("/"), HTTP_GET, []() {
    if (!autorizado()) return;
    enviarPaginaGz(PAGINA_GZ, sizeof PAGINA_GZ);
  });
  rotasComuns();
  // 0.8.6: o que muda algo é POST (ver origemOk); GET só lê
  server.on(F("/api/status"), HTTP_GET, apiStatus);
  server.on(F("/api/brilho"), HTTP_POST, apiBrilho);
  server.on(F("/api/principal"), HTTP_POST, apiPrincipal);   // 0.7.7 (no lugar de /api/periodo e /api/par)
  server.on(F("/api/graficos"), HTTP_POST, apiGraficos);
  server.on(F("/api/rodizio"), HTTP_POST, apiRodizio);
  server.on(F("/api/salvar"), HTTP_POST, apiSalvar);
  server.on(F("/api/padrao"), HTTP_POST, apiPadrao);
  server.on(F("/api/senha"), HTTP_POST, apiSenha);
  server.on(F("/api/redes"), HTTP_POST, apiRedes);
  server.on(F("/api/wifi"), HTTP_POST, apiWifi);
  server.on(F("/api/protecao"), HTTP_POST, apiProtecao);
  server.on(F("/api/atualizacao"), HTTP_POST, apiAtualizacao);   // 0.7.2
  server.on(F("/api/instalar"), HTTP_POST, apiInstalar);         // 0.7.4
  server.on(F("/api/cpu"), HTTP_POST, apiCpu);
  if (DIAG) server.on(F("/api/zerar"), HTTP_POST, apiZerar);   // 0.7.9: sem estatísticas na Estável
  server.on(F("/api/servidores"), HTTP_POST, apiServidores);
  server.on(F("/api/dns"), HTTP_POST, apiDns);
  server.onNotFound([]() { responder(404, "não encontrado"); });
  server.begin();
}

// ---------------------------------------------------------------------------
// setup / loop
// ---------------------------------------------------------------------------
// Amostras de 1 s: alimentação, heap, maior bloco, fragmentação e sinal. A leitura da
// alimentação leva ~0,1 ms; 1 vez por segundo não atrapalha o Wi-Fi.
static void amostrar() {
  if (millis() - amostraMs < 1000) return;
  amostraMs = millis();
  stVcc.add((int32_t)((uint32_t)ESP.getVcc() * 1000 / 1024));   // unidades de 1/1024 V
  stHeap.add((int32_t)ESP.getFreeHeap());
  uint32_t b = ESP.getMaxFreeBlockSize();
  if (b < blocoMin) blocoMin = b;
  uint8_t f = ESP.getHeapFragmentation();
  stFrag.add(f);                           // 0.6.5: P50
  if (f > fragMax || (f && !fragMaxMs)) { fragMaxT = agoraParede(); fragMaxMs = millis() | 1; }   // 0.6.5: hora do máximo
  if (f > fragMax) fragMax = f;
  if (WiFi.status() == WL_CONNECTED) stRssi.add(WiFi.RSSI());
}

static void apiZerar() {
  if (!autorizado()) return;
  stLoop.zerar(); stDesenho.zerar(); stHandshake.zerar(); stHandshakeHist.zerar(); stDns.zerar(); stVcc.zerar(); stHeap.zerar(); stRssi.zerar();
  stFrag.zerar(); fragMaxT = fragMaxMs = 0; loopMaxUs = loopMaxT = loopMaxMs = 0; loopMaxCtx = 0; loopMaxRota[0] = 0;   // 0.6.5
  blocoMin = UINT32_MAX; fragMax = 0; silencioMaxMs = 0; historicoMsMax = 0; loopUltimo = 0;
  blocoMinVisto = UINT32_MAX; blocoMinT = blocoMinMs = 0; blocoLogAbaixo = MEM_LIMITE_LOG;   // 0.6.4
  registrarD("estatísticas do diagnóstico zeradas");
  responder(200, "ok");
}

// 0.6.4: hora de um evento guardado com hora de parede t (0 sem NTP) e marca ms (millis() | 1).
// Sem NTP no momento do evento, a hora é calculada depois pela marca; sem NTP até agora, "+N s".
static void horaEvento(uint32_t t, uint32_t ms, char* out, size_t n) {
  uint32_t ag = agoraParede();
  if (!t && ag && ms) t = ag - desde(ms) / 1000;
  if (t) textoHora(t, out, n);
  else snprintf_P(out, n, PSTR("+%lus"), (unsigned long)((ms & ~1UL) / 1000));
}

static void __attribute__((noinline)) registrarMemoria(PGM_P oque, uint32_t v) {
  char a[16], b[16], c[16];
  kb(v, a, sizeof a); kb(ESP.getFreeHeap(), b, sizeof b); kb(ESP.getMaxFreeBlockSize(), c, sizeof c);
  char ctx[40]; ctx[0] = 0;
  if (memVolta & MV_WEB) strcat_P(ctx, PSTR(", página"));
  if (memVolta & MV_HIST) strcat_P(ctx, PSTR(", histórico"));
  if (memVolta & MV_WS) strcat_P(ctx, PSTR(", conexão do WS"));
  char o[16]; strncpy_P(o, oque, sizeof o); o[sizeof o - 1] = 0;
  registrarD("memória: %s novo %s (agora %s, bloco %s); volta com %s; WS %s", o, a, b, c,
            ctx[0] ? ctx + 2 : "só o loop", wsAberto ? "aberto" : "fechado");
}

static void vigiarMemoria() {
  uint32_t m = umm_free_heap_size_min();
  if (m < heapMinVisto) {
    heapMinVisto = m; heapMinT = agoraParede(); heapMinMs = millis() | 1;
    if (m < heapLogAbaixo) { heapLogAbaixo = m > 512 ? m - 512 : 0; registrarMemoria(PSTR("heap mínimo"), m); }
  }
  if (blocoMin < blocoMinVisto) {
    blocoMinVisto = blocoMin; blocoMinT = agoraParede(); blocoMinMs = millis() | 1;
    if (blocoMin < blocoLogAbaixo) { blocoLogAbaixo = blocoMin > 512 ? blocoMin - 512 : 0; registrarMemoria(PSTR("menor bloco"), blocoMin); }
  }
  memVoltaAnterior = memVolta;             // 0.6.5: contexto da volta medida no começo da próxima
  memVolta = 0;
  if (DIAG) memcpy(webRotaAnterior, webRota, sizeof webRotaAnterior);
  webRota[0] = 0;   // 0.6.9
}

// ---------------------------------------------------------------------------
// 0.7.4: instalação pelo GitHub (modo atualização). Medido em 01/12: o servidor de arquivos ignora o MFLN e
// manda registros de 16 KB, mas responde a Range com o cabeçalho num registro e os dados em outro (dados +
// 24 B): pedaços de 2 KB cabem no buffer de 4 KB mesmo que um dia ele junte os dois (~3,0 KB). Keep-alive:
// 300 pedidos numa conexão só, sem fechamento. Link assinado vale ~1 h; 401/403/404/410 → pede de novo.
// ---------------------------------------------------------------------------
#define ATU_PEDACO        2048
#define ATU_INST_PRAZO_MS (10UL * 60000UL)
#define ATU_TENTATIVAS    4                // por pedaço

static void atuMsg(PGM_P fmt, ...) {       // resultado da instalação: log, tela e memória RTC
  va_list ap; va_start(ap, fmt); vsnprintf_P(atuInstMsg, sizeof atuInstMsg, fmt, ap); va_end(ap);
  atuGuardarMsg();
  registrar("atualização: %s", atuInstMsg);
}

static void telaAtu(const char* l2, const char* l3) {
  char l1[32]; snprintf_P(l1, sizeof l1, PSTR("Atualizando para %s"), atuM.versao[0] ? atuM.versao : "...");
  logoDesenhar(saidaTFT, l1, l2, l3, FW_VERSAO);
}

static void atuCaminhoBin(char* cam) {
  if (!atuAlvoEst) snprintf_P(cam, ATU_LOC_MAX, PSTR("/AlexLucs/BTC-Clock/releases/download/teste/%s"), atuM.arquivo);
  else snprintf_P(cam, ATU_LOC_MAX, PSTR("/AlexLucs/BTC-Clock/releases/download/v%s/%s"), atuM.versao, atuM.arquivo);
}

// Um pedaço [ini, fim] do .bin, seguindo os redirecionamentos (host e cam passam a ser os do servidor de
// arquivos). 1 = ok; 0 = erro (atuErro); -1 = link vencido ou recusado (pedir de novo pelo github.com).
static int atuPedaco(const char*& host, const char*& aberto, char* cam, char* loc, uint32_t ini, uint32_t fim,
                     uint8_t* dst) {
  size_t len = fim - ini + 1;
  for (uint8_t salto = 0; salto < ATU_SALTOS; salto++) {
    if (aberto != host || !tls.connected()) {
      if (!abrirTls(host, 443)) { atuErroP(PSTR("%s"), ultimoErro); return 0; }
      aberto = host;
    }
    uint32_t prazo = millis() + PRAZO_REDE_MS + 4000;
    int n = snprintf_P(trabalho, sizeof trabalho, PSTR(" HTTP/1.1\r\nHost: %s\r\nRange: bytes=%lu-%lu\r\nUser-Agent: BTC-Clock/" FW_VERSAO
                       "\r\nAccept: */*\r\nConnection: keep-alive\r\n\r\n"), host, (unsigned long)ini, (unsigned long)fim);
    size_t nc = strlen(cam);
    if (tls.write((const uint8_t*)"GET ", 4) != 4 || tls.write((const uint8_t*)cam, nc) != nc ||
        tls.write((const uint8_t*)trabalho, (size_t)n) != (size_t)n) { atuErroP(PSTR("envio para %s"), host); return 0; }
    long tam, rIni; bool fechar, chunked;
    int st = atuCabecalho(loc, ATU_LOC_MAX, tam, fechar, chunked, prazo, &rIni);
    if (st == -2) { atuErroP(PSTR("Location maior que %u B"), ATU_LOC_MAX); return 0; }
    if (st < 0) { atuErroP(PSTR("sem resposta de %s"), host); return 0; }
    if (st == 301 || st == 302 || st == 303 || st == 307 || st == 308) {
      if (!loc[0]) { atuErroP(PSTR("redirecionamento sem Location")); return 0; }
      atuDescartarCorpo(tam, fechar, chunked, aberto, prazo);
      if (!atuRedirecionar(loc, host, aberto, cam)) return 0;
      continue;
    }
    if (st == 401 || st == 403 || st == 404 || st == 410) {
      tls.stop(); aberto = nullptr;
      if (host == GH_HOST) { atuErroP(PSTR("HTTP %d do github.com (arquivo %s)"), st, atuM.arquivo); return 0; }
      atuErroP(PSTR("HTTP %d do servidor de arquivos (link vencido?)"), st);
      return -1;
    }
    if (st != 206) { tls.stop(); aberto = nullptr; atuErroP(PSTR("HTTP %d de %s (esperado 206)"), st, host); return 0; }
    if (chunked || tam != (long)len || rIni != (long)ini) {
      tls.stop(); aberto = nullptr;
      atuErroP(PSTR("pedaço diferente do pedido (%ld B em %ld; pedido %u B em %lu)"), tam, rIni, (unsigned)len, (unsigned long)ini);
      return 0;
    }
    if (!lerBytes((char*)dst, len, prazo)) {
      tls.stop(); aberto = nullptr;
      char e[32]; int cod = tls.getLastSSLError(e, sizeof e);
      atuErroP(PSTR("pedaço incompleto em %lu (TLS %d, %s)"), (unsigned long)ini, cod, e);
      return 0;
    }
    if (fechar) { tls.stop(); aberto = nullptr; }
    return 1;
  }
  atuErroP(PSTR("redirecionamentos demais"));
  return 0;
}

// Relê da flash a imagem gravada pelo Updater (antes do end(), que é quem autoriza a cópia) e confere o
// SHA-256. O Updater pode trocar o byte 2 (modo da flash) no cabeçalho: na conta entra o original.
static bool atuReler(uint8_t byte2, uint8_t* tmp) {
  uint32_t tam = atuM.tamanho;
  uint32_t inicio = FS_start - 0x40200000 - ((tam + FLASH_SECTOR_SIZE - 1) & ~(uint32_t)(FLASH_SECTOR_SIZE - 1));
  br_sha256_context h;
  br_sha256_init(&h);
  for (uint32_t off = 0; off < tam; off += ATU_PEDACO) {
    uint32_t k = tam - off < ATU_PEDACO ? tam - off : ATU_PEDACO;
    if (!ESP.flashRead(inicio + off, (uint32_t*)tmp, (k + 3) & ~3u)) return atuErroP(PSTR("leitura da flash em 0x%lx"), (unsigned long)(inicio + off));
    if (off == 0) tmp[2] = byte2;
    br_sha256_update(&h, tmp, k);
    yield();
  }
  uint8_t hash[32];
  br_sha256_out(&h, hash);
  if (memcmp(hash, atuM.sha256, 32)) return atuErroP(PSTR("a imagem relida da flash não confere com o manifesto"));
  return true;
}

static bool instalar() {
  uint32_t t0 = millis();
  char* buf = (char*)malloc(ATU_LOC_MAX + ATU_MAX_MANIFESTO);   // manifesto; depois, o Location
  char* cam = (char*)malloc(ATU_LOC_MAX);
  uint8_t* ped = (uint8_t*)malloc(ATU_PEDACO);
  bool ok = false;
  tlsAtu = true;
  atuErro[0] = 0;
  do {
    if (!buf || !cam || !ped) { atuErroP(PSTR("sem memória (%u B livres)"), (unsigned)ESP.getFreeHeap()); break; }
    telaAtu("Conferindo a versão...", "Não desligue o relógio");
    if (!atuObterManifesto(buf, atuM)) break;
    telaAtu("Conferindo a versão...", "Não desligue o relógio");   // agora com o número da versão
    int cmpV = versaoComparar(atuM.versao, FW_VERSAO);   // 0.7.9: a troca de variante aceita a mesma versão
    if (atuTrocaVar && cmpV < 0) { atuErroP(PSTR("a Estável publicada (%s) é mais velha: marque a nova como latest"), atuM.versao); break; }
    if (!atuTrocaVar && cmpV <= 0) { atuErroP(PSTR("a publicada (%s) não é mais nova"), atuM.versao); break; }
    {                                      // 0.7.9: o arquivo assinado tem de ser da variante pedida
      size_t na = strlen(atuM.arquivo);
      bool ehDev = na > 8 && !strcmp_P(atuM.arquivo + na - 8, PSTR("_dev.bin"));   // 0.8.0: Estável sem sufixo
      if (ehDev == atuAlvoEst) { atuErroP(PSTR("o manifesto aponta para a outra variante (%s)"), atuM.arquivo); break; }
    }
    if (atuM.config > CFG_VERSAO) { atuErroP(PSTR("configuração da %s incompatível"), atuM.versao); break; }
    if (atuM.tamanho > ESP.getFreeSketchSpace()) { atuErroP(PSTR("%lu B: maior que o espaço da OTA (grave antes o Atualizador)"), (unsigned long)atuM.tamanho); break; }
    if (!Update.begin(atuM.tamanho)) { atuErroP(PSTR("Update.begin: %s"), Update.getErrorString().c_str()); break; }
    registrar("atualização: baixando %s (%lu B)", atuM.versao, (unsigned long)atuM.tamanho);
    atuCaminhoBin(cam);
    const char* host = GH_HOST;
    const char* aberto = nullptr;
    br_sha256_context h;
    br_sha256_init(&h);
    uint32_t off = 0, pedidos = 0, refeitos = 0;
    uint8_t tent = 0, byte2 = 0, pctMostrado = 255;
    bool falhou = false;
    while (off < atuM.tamanho) {
      if (millis() - t0 > ATU_INST_PRAZO_MS) { atuErroP(PSTR("prazo de 10 min esgotado em %lu de %lu B"), (unsigned long)off, (unsigned long)atuM.tamanho); falhou = true; break; }
      uint32_t fim = off + ATU_PEDACO > atuM.tamanho ? atuM.tamanho - 1 : off + ATU_PEDACO - 1;
      int r = atuPedaco(host, aberto, cam, buf, off, fim, ped);
      pedidos++;
      if (r == 1) {
        size_t len = fim - off + 1;
        if (off == 0) {
          if (ped[0] != 0xE9) { atuErroP(PSTR("o arquivo não é uma imagem do ESP8266")); falhou = true; break; }
          byte2 = ped[2];
        }
        br_sha256_update(&h, ped, len);
        if (Update.write(ped, len) != len) { atuErroP(PSTR("gravação: %s"), Update.getErrorString().c_str()); falhou = true; break; }
        off += len; tent = 0;
        uint8_t pct = (uint8_t)((uint64_t)off * 100 / atuM.tamanho);
        if (pct / 5 != pctMostrado / 5 || pctMostrado == 255) {
          pctMostrado = pct;
          char l2[24]; snprintf_P(l2, sizeof l2, PSTR("Baixando: %u%%"), pct);
          telaAtu(l2, "Não desligue o relógio");
        }
        continue;
      }
      tls.stop(); aberto = nullptr;
      if (r < 0) { host = GH_HOST; atuCaminhoBin(cam); }       // link vencido: de novo pelo github.com
      if (++tent >= ATU_TENTATIVAS) { falhou = true; break; }
      refeitos++;
      registrarD("atualização: pedaço em %lu falhou (%s); tentativa %u", (unsigned long)off, atuErro, tent + 1);
      delay(1000UL * tent);
    }
    tls.stop();
    if (falhou) break;
    uint8_t hash[32];
    br_sha256_out(&h, hash);
    if (memcmp(hash, atuM.sha256, 32)) { atuErroP(PSTR("o arquivo baixado não confere com o manifesto")); break; }
    telaAtu("Conferindo a gravação...", "Não desligue o relógio");
    if (!atuReler(byte2, ped)) break;
    if (!Update.end()) { atuErroP(PSTR("Update.end: %s"), Update.getErrorString().c_str()); break; }
    registrar("atualização: %lu B em %lu pedidos (%lu refeitos), %lu s", (unsigned long)atuM.tamanho, (unsigned long)pedidos,
              (unsigned long)refeitos, (unsigned long)((millis() - t0) / 1000));
    ok = true;
  } while (false);
  tls.stop();
  tlsAtu = false;
  free(buf); free(cam); free(ped);
  return ok;
}

static void setupAtualizacao() {
  pinMode(PINO_GPIO4, INPUT_PULLUP);
  tls.reservarPilha();
  carregarConfig();
  analogWriteRange(1023);
  analogWrite(PINO_LUZ, 1023);
  iniciarTela();
  aplicarBrilho(brilho);
  registrar("%s %s: modo atualização, partida %lu", FW_NOME, FW_VERSAO FW_VAR, (unsigned long)boots);
  telaAtu("Conectando ao Wi-Fi...", "Não desligue o relógio");
  iniciarWifi();
  bool ok = false;
  if (WiFi.status() != WL_CONNECTED || modoAP) atuErroP(PSTR("sem Wi-Fi"));
  else {
    ajustarServidoresDns(true);
    ok = instalar();
  }
  if (ok) {
    atuMsg(PSTR("%s%s instalada (antes %s)"), atuM.versao, atuAlvoEst ? "" : " dev", FW_VERSAO FW_VAR);
    telaAtu("Gravado. Reiniciando...", "Não desligue o relógio");
    delay(1500);
    reiniciarPor(atuPedidoAuto ? MR_GIT_AUTO : MR_GIT_BOTAO);   // o eboot copia a imagem nova na partida
  }
  atuMsg(PSTR("não instalada: %s"), atuErro);
  logoDesenhar(saidaTFT, "Atualização não instalada", atuErro, "O firmware atual continua", FW_VERSAO);
  delay(6000);
  reiniciarPor(MR_ATU);                    // sem o pedido na RTC: partida normal, no firmware atual
}

// 0.7.5: atualização automática. Versão nova (que cabe) com a opção ligada: instala entre 02:00 e 05:00,
// no máximo uma tentativa automática por dia (o dia fica na RTC: uma falha não vira repetição em laço).
static void pedirInstalacao();
static void vigiarAutomatica() {
  static uint32_t conferidoMs = 0;
  if (conferidoMs && desde(conferidoMs) < 30000) return;   // confere a cada 30 s
  conferidoMs = millis() | 1;
  if (!atuAuto || atuEstado != AT_NOVA || !atuCabe || atuPendente || atuVerificando || atuInstalarEm) return;
  if (WiFi.status() != WL_CONNECTED || modoAP || wifiTestando) return;
  time_t t = time(nullptr);
  if (t < 1700000000) return;
  struct tm lt; localtime_r(&t, &lt);
  if (lt.tm_hour < ATU_AUTO_H0 || lt.tm_hour >= ATU_AUTO_H1) return;
  uint32_t dia = (uint32_t)((t + FUSO_S) / 86400);
  if (dia == atuAutoDia) return;
  atuAutoDia = dia;
  rtcGravar(25, dia);
  registrar("atualização automática: instalando %s", atuM.versao);
  atuInstalarAuto = true;
  atuInstalarEm = millis() | 1;
}

// Pedido da página: reinicia em modo atualização
static void pedirInstalacao() {
  rtcGravar(6, atuInstalarVar ? RTC_ATU_VAR_E : atuInstalarAuto ? RTC_ATU_AUTO : RTC_ATU_PEDIDO);
  if (atuInstalarVar) registrar("atualização: reiniciando para instalar a Estável");
  else registrar("atualização: reiniciando para instalar %s", atuM.versao);
  reiniciarPor(MR_ATU);
}

// 0.7.2: com 60 s de partida a contagem de travamentos zera (no modo seguro também: "Reiniciar" volta ao normal)
static void vigiarTravas() {
  static bool feito = false;
  if (feito || millis() < TRAVA_ZERA_MS) return;
  feito = true;
  if (!travasSeguidas) return;
  rtcGravar(4, 0);
  registrarD("partida estável por 60 s: contagem de travamentos zerada (eram %lu)", (unsigned long)travasSeguidas);
  travasSeguidas = 0;
}

static void gerarSenhaSeFaltar() {
  if (!senhaGerarNaPartida) return;        // sem senha válida salva: gerar com o rádio ligado (aleatório de fato)
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  delay(20);
  gerarSenha(senhaWeb);
  senhaNaoVista = true; senhaTelaDesdeMs = millis();
  registrar("senha aleatória nova gerada (mostrada na tela até o primeiro login)");
  salvarConfig();
}

// ---------------------------------------------------------------------------
// 0.7.2: modo seguro. 3 travamentos seguidos (exceção ou watchdog) antes de 60 s de partida: esta partida
// sobe só com a tela, o Wi-Fi e a página mínima (gravar firmware, log, reiniciar). Nada da Binance, do
// NTP, do histórico nem da proteção. "Reiniciar" (ou 60 s aqui) zera a contagem: a próxima partida é normal.
// Se o travamento for no próprio Wi-Fi ou na tela, nem o modo seguro sobe: Atualizador ou USB-TTL.
// ---------------------------------------------------------------------------
static const char PAGINA_SEGURA[] PROGMEM =
  "<!doctype html><html lang=\"pt-BR\"><head><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
  "<title>BTC Clock: modo seguro</title></head><body style=\"font-family:system-ui,sans-serif;background:#111;color:#ddd;max-width:640px;margin:auto;padding:16px\">"
  "<h2 style=\"color:#f7931a\">BTC Clock " FW_VERSAO ": modo seguro</h2>"
  "<p>O firmware travou 3 vezes seguidas antes de completar 60 s. Esta partida só tem a gravação de firmware.</p>"
  "<p><a style=\"color:#f7931a\" href=\"/update\">Gravar firmware</a> · "
  "<a style=\"color:#f7931a\" href=\"https://github.com/AlexLucs/BTC-Clock/releases\" target=\"_blank\" rel=\"noopener\">Versões no GitHub</a> · "
  "<a style=\"color:#f7931a\" href=\"/api/log\">Log</a></p>"
  "<form method=\"post\" action=\"/api/reiniciar\"><button>Reiniciar normalmente</button></form></body></html>";

static void telaSeguro() {
  char l2[40], l3[48];
  if (WiFi.isConnected()) snprintf_P(l2, sizeof l2, PSTR("Acesse %s"), WiFi.localIP().toString().c_str());
  else strcpy_P(l2, PSTR("Conectando..."));
  snprintf_P(l3, sizeof l3, PSTR("Senha: %s"), senhaWeb);
  logoDesenhar(saidaTFT, "Modo seguro", l2, l3, FW_VERSAO);
}

static void setupSeguro() {
  pinMode(PINO_GPIO4, INPUT_PULLUP);
  tls.reservarPilha();
  carregarConfig();
  analogWriteRange(1023);
  analogWrite(PINO_LUZ, 1023);
  iniciarTela();
  aplicarBrilho(brilho);
  registrar("%s %s: MODO SEGURO (%lu travamentos seguidos antes de 60 s), partida %lu, reset: %s", FW_NOME, FW_VERSAO FW_VAR,
            (unsigned long)travasSeguidas, (unsigned long)boots, ESP.getResetReason().c_str());
  telaSeguro();
  gerarSenhaSeFaltar();
  iniciarWifi();
  server.on(F("/"), HTTP_GET, []() {
    if (!autorizado(true)) return;
    cabecalhoPagina();
    server.send_P(200, "text/html; charset=utf-8", PAGINA_SEGURA);
  });
  server.on(F("/api/status"), HTTP_GET, []() {   // o que a página /update usa
    if (!autorizado(true)) return;
    uint32_t livre = ESP.getFreeSketchSpace();
    snprintf_P(trabalho, sizeof trabalho, PSTR("{\"versao\":\"" FW_NOME " " FW_VERSAO " (modo seguro)\",\"sketch\":\"%u B\","
               "\"proxima_max\":\"%lu B\",\"proxima_max_b\":%lu}"), ESP.getSketchSize(), (unsigned long)livre, (unsigned long)livre);
    server.send(200, F("application/json"), trabalho);
  });
  rotasComuns();
  server.onNotFound([]() { responder(404, "não encontrado (modo seguro)"); });
  server.begin();
  registrar("modo seguro: página mínima pronta");
}

static void loopSeguro() {
  server.getServer().podar(WEB_MAX_ESPERA);
  server.handleClient();
  vigiarWifi();
  vigiarTravas();
  static uint32_t ipMostrado = 1;
  static bool apAntes = false;
  if (modoAP) { telaSemWifi(); apAntes = true; }
  else {
    uint32_t ip = WiFi.isConnected() ? (uint32_t)WiFi.localIP() : 0;
    if (ip != ipMostrado || apAntes) { ipMostrado = ip; apAntes = false; telaSeguro(); }
  }
  if (reiniciarEm && (int32_t)(millis() - reiniciarEm) >= 0) reiniciarPor(MR_WEB);
}

void setup() {
  // 0.7.8: sem Serial (o log fica só no anel e na página; com o USB-TTL ligado nada sai pela UART)
  contarBoot();
  if (modoSeguro) { setupSeguro(); return; }   // 0.7.2
  if (modoAtualizacao) { setupAtualizacao(); return; }   // 0.7.4 (não volta: reinicia no fim)
  pinMode(PINO_GPIO4, INPUT_PULLUP);       // sem peça ligada; só evita pino solto
  tls.reservarPilha();                     // 0.5.1: pilha da BearSSL (6 KB) fixa, no começo do heap
  carregarConfig();                        // antes da tela (brilho, inicialização) e do Wi-Fi

  analogWriteRange(1023);                  // core 3.x: padrão mudou para 255
  analogWrite(PINO_LUZ, 1023);             // luz apagada até a tela estar limpa
  iniciarTela();
  telaConectando("");                      // logo e versão já na partida
  aplicarBrilho(brilho);

  registrar("%s %s, partida %lu, reset: %s", FW_NOME, FW_VERSAO FW_VAR, (unsigned long)boots,
            ESP.getResetReason().c_str());
  registrarPartida();                      // 0.6.9: desligado antes de 10 s na partida anterior? senha na tela
  if (atuInstMsg[0] == ATU_MSG_PAGINA) {    // 0.8.2: gravada pela página; sem MR_OTA (reinício perdido) não vale
    char antes[24]; strlcpy(antes, atuInstMsg + 1, sizeof antes);
    if (motivoUltimo == MR_OTA)
      snprintf_P(atuInstMsg, sizeof atuInstMsg, PSTR("%s gravada pela página (antes %s)"), FW_VERSAO FW_VAR, antes);
    else atuInstMsg[0] = 0;
    atuGuardarMsg();
  }
  if (motivoUltimo == MR_OTA || motivoUltimo == MR_ATU || motivoUltimo == MR_GIT_BOTAO || motivoUltimo == MR_GIT_AUTO) {
    if (atuInstMsg[0]) registrar("atualização: última instalação: %s", atuInstMsg);
  }
  if (travasSeguidas) registrar("partida depois de um travamento (%lu seguido(s); %u levam ao modo seguro)",
                                (unsigned long)travasSeguidas, TRAVAS_MODO_SEGURO);

  preloop_update_frequency();              // CPU salva já na partida (desenho e handshake mais rápidos)
  gerarSenhaSeFaltar();
  iniciarWifi();

  settimeofday_cb([](bool deSntp) {
    if (!deSntp) return;
    ntpSincronias++;
    ntpUltimaMs = millis();
    if (!ntpOk) {
      ntpOk = true;
      if (ipDesdeMs) registrarD("NTP sincronizado (%lu s depois do IP)", (unsigned long)((desde(ipDesdeMs)) / 1000));
      else registrarD("NTP sincronizado");
    }
  });
  ajustarServidoresDns();                  // antes do NTP (ver NTP1)
  configTime(FUSO, NTP1, NTP2, NTP3);

  iniciarWeb();
  registrarD("servidor web pronto");
  redesenhar = true;
}

// 0.6.9: volta do loop acima de 3 s vai ao log com o contexto e a rota da página (no máximo 1 por minuto)
static void __attribute__((noinline)) registrarVoltaLonga(uint32_t dt) {
  if (voltaLongaLogMs && desde(voltaLongaLogMs) < 60000) return;
  voltaLongaLogMs = millis() | 1;
  char u[16], c[48]; tempo(dt, u, sizeof u); c[0] = 0;
  if (memVoltaAnterior & MV_WEB) strcat_P(c, PSTR(", página"));
  if (memVoltaAnterior & MV_HIST) strcat_P(c, PSTR(", histórico"));
  if (memVoltaAnterior & MV_WS) strcat_P(c, PSTR(", conexão do WS"));
  if (memVoltaAnterior & MV_TELA) strcat_P(c, PSTR(", desenho"));
  registrarD("volta longa %s (%s%s%s)", u, c[0] ? c + 2 : "só o loop", webRotaAnterior[0] ? "; " : "", webRotaAnterior);
}

void loop() {
  if (modoSeguro) { loopSeguro(); return; }   // 0.7.2
  uint32_t agora = micros();
  if (DIAG && loopUltimo) {                // 0.7.9: medição das voltas só no desenvolvimento
    uint32_t dt = agora - loopUltimo;
    stLoop.add((int32_t)dt);
    if (dt > loopMaxUs) { loopMaxUs = dt; loopMaxT = agoraParede(); loopMaxMs = millis() | 1; loopMaxCtx = memVoltaAnterior;   // 0.6.5
      memcpy(loopMaxRota, webRotaAnterior, sizeof loopMaxRota); }
    if (dt > 3000000UL) registrarVoltaLonga(dt);   // 0.6.9
  }
  loopUltimo = agora;
  if (DIAG) amostrar();                    // 0.7.9
  if (uint8_t n = server.getServer().podar(WEB_MAX_ESPERA)) {   // 0.6.7
    webCortadas += n; memVolta |= MV_WEB;
  }
  server.handleClient();
  vigiarWifi();
  vigiarCotacao();
  vigia();
  atualizarTela();
  if (rodizioLogMs && desde(rodizioLogMs) >= 3000) registrarRodizio();   // 0.6.0
  if (DIAG) vigiarMemoria();               // 0.6.4; 0.7.9: só no desenvolvimento
  vigiarPartida();                         // 0.6.9
  vigiarTravas();                          // 0.7.2
  vigiarAtualizacao();                     // 0.7.2: proteção desligada → momento sorteado
  vigiarAutomatica();                      // 0.7.5

  if (reiniciarEm && (int32_t)(millis() - reiniciarEm) >= 0) {
    reiniciarPor(MR_WEB);
  }
  if (atuInstalarEm && desde(atuInstalarEm) >= 500) pedirInstalacao();   // 0.7.4
}
