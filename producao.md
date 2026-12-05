# BTC Clock: variantes Estável e Desenvolvimento

Objetivo (Leon, 05/12): uma variante sem os dados e mecanismos de diagnóstico, para gastar menos RAM (prioridade) e flash, sem restos do desenvolvimento, com migração entre as variantes nas versões futuras.

**Histórico:** criada na 0.7.9 como "produção" (sufixo " P", `manifest_p.txt`, troca nos dois sentidos pela página). **Na 0.8.0 (05/12) os nomes e os canais foram unificados (pedido do Leon):** variante = canal de atualização, só **Estável** e **Desenvolvimento**; a página só oferece passar do Desenvolvimento à Estável; a volta é manual.

## Resultado medido (0.8.0, compilada aqui; mesmo MD5 em outra pasta)

| | Estável | Desenvolvimento |
|---|---|---|
| Arquivo | `BTC_Clock_0.8.0.bin` | `BTC_Clock_0.8.0_dev.bin` |
| Texto no binário / versão na página | "BTC Clock 0.8.0" | "BTC Clock 0.8.0 dev" |
| Tamanho | **475.696 B** | 494.256 B |
| MD5 | `5a2de0786f90ecfffc2991c591a74c47` | `d4e546480142053a998d8c3a94c42afd` |
| RAM estática | **50.400 B** | 53.120 B |
| Página (gzip) | 10.285 B | 11.191 B |
| Recebe atualizações de | release **latest** (`manifest.txt`) | release **teste** (`manifest_dev.txt`) |

Contra a 0.7.8 (493.328 B, 53.320 B de RAM), a Estável tem −17,6 KB de flash e −2.920 B de RAM. De onde saiu a RAM: estatísticas (`estat.h` vazio) 1.052 B; anel do log 1.536 → 384 B; rotas das voltas longas 54 B; credenciais de reserva do Wi-Fi lidas na hora 196 B (nas duas variantes); heap com os padrões do core.

## Como funciona

1. **Um código só.** `build/compilar.sh <amb> <sketch> <saída> [ssl] [dev|estavel]`. Na Estável o sketch é copiado para `<amb>/variante_estavel/` e o build.opt troca `-DUMM_INFO=1`/`-DUMM_STATS_FULL=1` por `-DESTAVEL=1`; pasta de compilação separada (`build_BTC_Clock_estavel`). No código: `DIAG` (= `!ESTAVEL`) em `if (DIAG) { … }`, `registrarD(...)` para linhas de diagnóstico do log, `Estat<>` vazio na Estável.
2. **Página nas duas variantes.** `gerar_pagina.py` gera as duas no mesmo `pagina.h` sob `#if ESTAVEL`; a Estável sem os trechos entre `<!--diag-->`/`<!--/diag-->` (HTML) e `/*diag*/`/`/*fim*/` (JS).
3. **Mesma configuração.** `ConfigDados` igual; a opção antiga de canal (`CANAL_TESTE`) fica guardada como veio, sem efeito.
4. **Identidade.** `/api/status` traz `estavel` (0/1), `atu_chave` e `atu_teste` (= Desenvolvimento). A página `/update` recusa só o mesmo texto de versão, então trocar de variante na mesma versão funciona.
5. **Publicação (Actions).** Compila as duas, confere os textos e os MD5 (`md5_esperado.txt`: linhas `X` e `Xdev`), assina `manifest.txt` e `manifest_dev.txt`; publica os dois `.bin`, os manifestos e o fonte na release vX e na `teste`. O `assinar.py` confere que um `_dev.bin` tem "… dev" e que os outros não têm.
6. **No relógio.** Cada variante lê o manifesto do seu canal; o instalador recusa um manifesto que aponte para o arquivo da outra variante (sufixo `_dev.bin`).
7. **Passagem à Estável** (só na página do Desenvolvimento): Atualizações → Variante → "Passar à Estável". `POST /api/instalar` com `variante=1`, pedido na RTC (`ATVE`), modo atualização com `latest/manifest.txt`; aceita a mesma versão, recusa mais velha ("marque a nova como latest"). Mesma segurança da atualização.
8. **Volta ao Desenvolvimento:** manual, "Atualizar firmware" com o `BTC_Clock_x.y.z_dev.bin`. A Estável responde 409 a `variante=1`.
9. **Transição (tirar quando não houver mais 0.7.9 de produção):** cada release leva também `BTC_Clock_X_P.bin` (cópia da Estável) e `manifest_p.txt`, porque a 0.7.9 de produção só lê esse manifesto e só aceita arquivo `_P.bin`. Ela os encontra na release latest e passa à Estável normal. As 0.7.7–0.7.9 de desenvolvimento leem `manifest.txt` e também passam à Estável.
10. **Regra para versões futuras.** Código novo de medição entra com `DIAG`/`registrarD` desde o começo; cada entrega compila e mede as duas variantes.

## O que fica de fora da Estável

- Seção Diagnóstico do status e da página e "Zerar estatísticas" (`/api/zerar` não existe).
- Amostras de 1 s, vigia de mínimos de memória, medição das voltas do loop e "volta longa".
- 60 das 104 linhas do log; ficam 44 de eventos (partida, modo seguro, vigia, rede, senha, configuração, partidas, OTA, atualização, reinício, pedido de outro site recusado).
- Medida da CPU na seção Processador.

Saíram das duas: o seletor de canal (0.8.0), as chaves `periodos`, `atu_publicado`, `atu_tamanho` do status. `proxima_max_b` continua (a página `/update` usa).

## Página: mudanças que voltavam (0.8.0)

Problema (Leon, 0.7.8 e 0.7.9): clicar várias vezes num campo de número (15 → 10) e o campo voltar a um valor anterior. Reproduzido no simulador: com cliques no ritmo de uma pessoa, o campo **terminava errado** (12 em vez de 10) e esse valor era enviado. Causa: a resposta de um comando anterior pedia o status, que sobrescrevia o campo durante os cliques; o envio adiado lia o valor sobrescrito.

Regra nova, para a página toda: o status só escreve nos controles quando, entre a saída do pedido e a chegada da resposta, não houve comando na fila ou a caminho, nenhum campo esperando o envio de 1 s e nenhum clique ou tecla (`mud`, `pendCmd`, `esperando`, `r.limpo`). Substitui o controle só das telas da 0.7.8. Testado no simulador com respostas de 0,3 s e 1,5 s: os três campos de número terminam no valor clicado; telas sem voltas.

## Não feito (opcional)

- Mensagens longas para a página como códigos (~280 B de RAM).
- `testeSsid/testePass` fora da RAM fixa (98 B).
- Gravar também o formato da 0.7.6 ao salvar (~0,5 KB de flash).
