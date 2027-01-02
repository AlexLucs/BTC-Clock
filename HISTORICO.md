# Histórico do firmware BTC Clock

Da versão mais nova para a mais antiga. Até a 0.8.7 estas notas ficavam no começo do `BTC_Clock.ino`.

## Próxima versão (ainda não lançada)

- Queda da internet: quando o roteador devolve um IP da rede local no lugar do servidor, o relógio não tenta mais conectar a ele. "Último erro" e a volta no log dizem "sem internet: DNS devolveu 192.168.x.x".
- Último IP (a reserva do DNS): só é guardado depois de uma resposta certa da Binance ou do GitHub; antes bastava a conexão abrir, e o roteador sem internet também abre.

## 0.8.9

- Ícone do relógio na aba do navegador, na página principal e na /update. É um desenho SVG dentro do próprio HTML: sem arquivo, rota nem pedido a mais.
- Log: cabe mais no mesmo espaço. A hora de cada linha ocupa 5 bytes, e não 17 (na página nada muda); "DNS: sem resposta" e "volta longa" por causa da rede saem uma vez por queda; servidores sem o domínio.
- Log: a volta do WebSocket diz quanto durou a queda, quantas tentativas falharam e por quê ("WS: voltou em 2 min 3 s, 7 falhas (última: HTTP 307 para …)").
- Redirecionamento na conexão do WebSocket: "Último erro" mostra o destino.
- Queda da internet: depois de uma falha de DNS, as duas tentativas seguintes vão direto ao último IP conhecido, sem esperar 3 s pelo DNS.
- Diagnóstico: hora do pior sinal do Wi-Fi.
- Página: um pacote perdido no Wi-Fi para o relógio por no máximo 2 s (eram até 3 s): a resposta é cortada na primeira espera esgotada.
- Página: com a aba escondida, não consulta o relógio; ao voltar, atualiza na hora.
- Log: "envio lento cortado" no máximo uma vez por hora, com a conta dos outros, e sem a "volta longa" do mesmo corte. A hora do último aparece no Diagnóstico.
- Corrigido: "Tempo de resolução" do DNS contava as consultas sem resposta; agora são só as respostas (as falhas continuam em "Respostas por origem").
- Corrigido: uma tentativa sem resposta podia repetir em "Último erro" a resposta de uma tentativa anterior.

## 0.8.8

- Revisão completa do código.
- Corrigido: estouro de 2 bytes ao cortar um texto longo na tela; "Procurar redes" contava a busca no prazo da resposta; um POST em /update sem arquivo reaproveitava o resultado do envio anterior; a página aceitava 4 KB a menos do que o limite mostrado; "Ativo há" e a média de tráfego voltavam a zero em 49,7 dias; cotação confirmada há mais de 24,8 dias.
- Conexão que não abre desiste em 4 s (eram 5 s).
- Diagnóstico: quedas do WebSocket por causa, hora do último erro, "Quedas do Wi-Fi" sem as tentativas, verificação de atualização com contexto próprio.
- Log: mensagens mais curtas e só de fatos que importam. Conexões e fechamentos de rotina não aparecem; numa falha longa, só a primeira linha e a volta; nenhuma linha termina no meio de um acento.
- Código: status dividido por seção, contexto da volta num lugar só, código sem uso removido.

## 0.8.7

O resultado da troca de rede aparece no topo da página; salvar sem mudança vai ao log.

## 0.8.6

Revisão geral. Rotas que mudam algo só por POST (o navegador não manda Sec-Fetch-Site em http://: os GET aceitavam pedidos de outros sites); página não abre dentro de outra. Vigia e histórico sem o estouro de 24,8 dias. OTA que falha na escrita não trava a seguinte. Salvar sem mudança não grava a flash. Página: aviso de relógio sem contato, janelas fecham com Esc ou clique fora.

## 0.8.5

Só as páginas: com uma janela aberta a página de baixo não rola; borda inteira na opção marcada; "Update" da /update bloqueado durante a conferência e o envio.

## 0.8.4

Só a página: lista dos pares da Binance numa janela (buscada pelo navegador) no lugar do link; resposta visual ao toque, botões bloqueados até o relógio responder e comando repetido ignorado.

## 0.8.3

Verificação de atualizações uma vez por semana; hora da última verificação e versão publicada encontrada guardadas na configuração salva (antiga reserva), para valerem depois de faltar energia.

## 0.8.2

"Última instalação" também para o firmware gravado pela página (/update); só no Desenvolvimento.

## 0.8.1

Página: lista de pares do menu editável e recentes (localStorage do navegador), link para os pares da Binance; a Estável não mostra a variante nem a última instalação.

## 0.8.0

Variantes e canais unificados: Estável (-DESTAVEL=1, release "latest", manifest.txt, BTC_Clock_x.bin) e Desenvolvimento (release "teste", manifest_dev.txt, BTC_Clock_x_dev.bin); sem seletor de canal; só o Desenvolvimento oferece a passagem à Estável. Página: o status não sobrescreve mais controles com mudança pendente (comando na fila, envio adiado ou clique depois do pedido).

## 0.7.9

Variante sem o Diagnóstico (estatísticas, medições, seções do status e da página), log só de eventos (anel de 384 B), heap com os padrões do core. Credenciais de reserva do Wi-Fi lidas na hora (−196 B de RAM).

## 0.7.8

Página: escolha de telas não volta mais por um status antigo (seq + pendente); gráficos comparados como conjunto. Tamanho (−25 KB): faces intermediárias do preço e da variação derivadas da maior (tela.cpp reduz por média de área), driver próprio da tela (lcd.h, sem TFT_eSPI), TLS só com P-256, statusHttp no lugar do sscanf, sem Serial.

## 0.7.7

Principal com até 3 pares e gráficos livres (período + par, até 3), rodízio agrupado por par; cotação inicial pelo REST; sonda que se ajusta (20 a 60 s); preço com no mínimo 2 casas; abertura do dia por par; constantes da RAM para a flash.

## 0.7.6

Sonda após 20 s sem confirmação e queda após 30 s de silêncio; DNS escolhido numa lista (Quad9, Cloudflare, Google, OpenDNS, AdGuard, NextDNS, DHCP da rede ou outro); a reserva é o DNS do DHCP da rede, zerado ao cair ou trocar de rede; motivo da partida após instalar pelo GitHub; até 3 pares da Binance (um por tela); fontes em nibbles (-10 KB) e página minificada.

## 0.7.5

Atualização automática (opção): versão nova detectada é instalada entre 02:00 e 05:00, no máximo uma tentativa automática por dia. Resposta da página que passa de 2 s (navegador que não lê) é cortada: até a 0.7.4 cada parte esperava até 5 s, e um GET /api/log parou o loop 21 s (01/12 19:21).

## 0.7.4

Instalação pelo GitHub ("Instalar agora" na página): reinicia em modo atualização (só tela, Wi-Fi e TLS), confere de novo o manifesto assinado, baixa o .bin em pedaços de 2 KB por Range (cabem no buffer TLS de 4 KB), confere o SHA-256 do que chegou e o da flash relida, e só então libera a cópia pelo eboot. Qualquer falha antes disso: reinício no firmware atual, intacto. Resultado na memória RTC.

## 0.7.3

Sonda após 15 s sem confirmação (pings não contam), queda se ela não responder em 10 s ou sem nenhum quadro por 25 s; textos de ajuda da página em uma linha.

## 0.7.2

Verificação de versão nova pelo GitHub (manifesto assinado, RSA-2048; ver atualizacao.h), uma vez por semana (0.8.3; antes a cada 24 h) na passada da proteção de tela ("Procurando atualizações" piscando) ou num momento sorteado com a proteção desligada, e pelo botão "Verificar agora"; aviso no topo da página; canal estável ou de teste. Passada da proteção com 10 s fixos. Modo seguro: 3 travamentos seguidos antes de 60 s → a próxima partida sobe só com Wi-Fi, a página mínima e a /update. A instalação pelo GitHub entra na 0.7.4.

## 0.7.1

Senha da tela de acesso em fonte grande (PS28, embaixo de "Senha:"); senha na tela por 1 min.

## 0.7.0

Tela de acesso "Acesse <IP> / Usuário: admin / Senha: ..." por 3 min; o mesmo firmware não é gravado de novo (página: versão escrita no arquivo; firmware: arquivo idêntico ao atual).

## 0.6.9

Senha na tela por 1 min quando a partida anterior foi desligada da tomada antes de 10 s (registro de partidas no setor da configuração); nenhuma senha escrita no firmware; senha gerada só vale se for salva; "Restaurar padrão" e troca de Wi-Fi informam falha ao salvar; "Restaurar padrão" e "Esquecer" esperam o teste de rede; apagar o setor sem alocação depois de apagar; pedidos de outros sites recusados (403), com OTA própria no lugar da ESP8266HTTPUpdateServer; voltas acima de 3 s no log com a rota da página; "Salvar" pela página registra o IP.

## 0.6.8

O lote termina quando um passo não tem nada a buscar (período tirado antes de ser buscado ou um novo que só copia de outro); antes ficava preso e o WebSocket não abria.

## 0.6.6

O lote do histórico anda um passo por volta do loop (um gráfico ou a abertura do dia, com a conexão aberta entre eles) e o WebSocket abre na volta seguinte: sem ~6 s seguidos de loop parado; "maior silêncio" não conta as reconexões pedidas pelo firmware; tela do gráfico sem MÁX/MÍN e com o período em 16 px ("6 H · 15 MIN"); página com os períodos em botões e a prévia da sequência.

## 0.6.5

Até 3 gráficos em rodízio (sempre do menor período para o maior), com a Principal entre eles ou não; vela em curso pelo preço do miniTicker (o stream não assina mais velas: ~35–40% menos mensagens); histórico dos gráficos num lote só (um pedido por intervalo da Binance); variação no dia (desde 00:00 de Brasília) na Principal, como opção; Diagnóstico com P50 e hora da fragmentação máxima, a volta do loop mais longa com hora e contexto, o último lote do histórico e a abertura do dia.

## 0.6.3

Servidor preferido que falhou volta de verdade a cada 30 min (a conexão estável na reserva é fechada para testá-lo; se ele falhar, volta na hora à reserva) e pode ser escolhido de novo na página para voltar já; os menus de servidores mostram o que está em uso e quando o preferido é tentado.

## 0.5.2

DNS próprio (dns_simples.cpp): 9.9.9.9 (Quad9) com prazo curto, o DNS do roteador se ele falhar e o último IP que funcionou como reserva; 9.9.9.9 também é o 1º DNS do sistema (NTP). Diagnóstico revisto: unidades no valor (KB, B, ms/s), ordem agora/último · P50 · extremos, linhas redundantes juntas, handshake separado por WebSocket e histórico, seção DNS, NTP com a última hora.

## 0.5.1

Histórico pelo api.binance.com (servidor no Brasil) com o data-api.binance.vision de reserva, voltando ao api.binance.com 30 min depois de uma falha; com o Gráfico desligado não há histórico nem velas no stream; na partida o WebSocket espera o NTP (até 15 s) para o histórico vir antes; pilha da BearSSL reservada na partida (menos fragmentação); volta do loop com P99,9.

## 0.5.0

Cliente TLS próprio e enxuto (tls_enxuto.cpp: só ECDHE-RSA-AES128-GCM-SHA256, o que os quatro servidores da Binance usam; medido com ferramentas/medir_binance.py); buffer de recepção começa em 4 KB (+325 B da BearSSL) e o histórico vem em páginas de 16 velas; quando um registro não cabe, o log diz o tamanho exato e o IP, e o buffer sobe direto para o nível em que ele cabe.

## 0.4.8

Histórico volta a começar pelo data-api.binance.vision; brilho limitado a 50% com a CPU a 160 MHz; depois do logo, a primeira tela só aparece quando já tem dados (sem a tela "aguardando"); buffer TLS de 16 KB só com heap para isso; loop com P99.

## 0.4.7

Diagnóstico com P50/P95 e extremos (estat.h): tensão de alimentação do chip, volta do loop, desenho, handshake, heap livre e sinal; maior silêncio da Binance; histórico troca de endereço na hora quando um falha (sem esperar 30 s) e o erro mostra o código TLS.

## 0.4.6

Senha aleatória por aparelho (página, OTA e rede BTC-Clock), mostrada na página ao ser gerada e na tela do relógio quando é preciso entrar em emergência; CPU 80/160 MHz na configuração (o core forçava 80 MHz a cada volta do loop) e frequência medida; histórico tenta de novo na hora quando o buffer TLS precisa subir (e não sobe dois níveis de uma vez).

## 0.4.5

WebSocket começa por data-stream.binance.vision e o histórico por api.binance.com (cada um com o outro endereço de reserva); DNS com 2 tentativas; teste de 160 MHz pela página (até reiniciar); Serial só de envio (sem o buffer de recepção no heap).

## 0.4.3

Tela "em configuração" com alguém na rede BTC-Clock; senha padrão da página = da rede; histórico em páginas de 20 velas; buffer TLS 6→8→16 KB por endereço; log em anel de 1,5 KB; buffers da configuração só durante o uso; paleta na cena; sem a fonte GLCD; lwIP lm2n.

## 0.4.2

Telas de partida e sem Wi-Fi (rede BTC-Clock), vigia de 30 min, página reorganizada.

## 0.4.1

Só WebSocket para a cotação (2 servidores, troca sozinho após 3 falhas); histórico com endereço reserva; buffer TLS de 16 KB só por endereço e só quando funciona; sem telas de teste nem escolha da inicialização (sempre a do original); /update pede confirmação.

## 0.4.0

~20 velas por período (3 h e 6 h com velas de 5 min agrupadas em 10 e 20 min).

## 0.3.1

Menos flash e memória (textos na flash com PSTR, página em gzip, sem printf/strtod de ponto flutuante, buffers grandes fora da pilha), períodos 3 h/6 h/1 dia/5 dias, histórico que falha tenta de novo sozinho, telas ligadas/desligadas por caixa de marcação.
