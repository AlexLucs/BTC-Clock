# Smart Weather Clock (SD / SD Pro): contexto do projeto

Última atualização: 05/12/2026. Último fato novo: **compilação local no WSL (Ubuntu) funcionando** com o `build/local.sh`: MD5 da 0.8.2 idênticos aos daqui; **0.8.2 publicada pelo `local.sh --publicar`** (workflow disparado em 05/12; resultado da execução e marcação como latest ainda não confirmados). **Nova regra de entrega (Leon, 05/12):** a cada mudança de código, entregar só os arquivos alterados do repositório + o roteiro de compilação e publicação (ver "Roteiro de entrega"); sem `.bin` compilados aqui. Antes, no mesmo dia: 0.8.2 ("Última instalação" do Desenvolvimento também para o firmware gravado pela página) e 0.8.1 (lista de pares do menu editável no navegador, link "Pares da Binance ↗", Estável sem as linhas da variante e da última instalação); Leon gravou a 0.8.1 dev pela página. Antes: 0.8.0 publicada, marcada como **latest** e testada nas duas variantes; 0.7.8 (−25 KB), 0.7.9 (variante sem diagnóstico) e 0.8.0 (variantes = canais). Detalhes das variantes também em `claude/producao.md`.

## Objetivo

Leon tem um Smart Weather Clock (ESP8266, tela 240×240). O projeto começou corrigindo o firmware original e passou a mostrar a **cotação do BTC em reais**: primeiro com scripts Python no PC que enviam imagens pela API do relógio; **desde 23/11 com firmware próprio, o `BTC Clock`** (antes `SDP_Btc`), que lê a Binance (WebSocket) direto, sem PC.

O plano inicial está completo. Focos seguintes: robustez, memória e tamanho (24/11), gráficos múltiplos e variação no dia (29/11), segurança do acesso (30/11), **atualização pelo GitHub feita pelo próprio relógio (01/12), com o objetivo primário de que uma falha de atualização nunca deixe o relógio inutilizado**, **outros pares da Binance** (03–04/12), **tamanho e variante sem diagnóstico** (05/12), **compilação e publicação a partir do PC do Leon** (05/12).

## Ambiente

- **PC:** Windows 11, PowerShell 7, Python por `py` (3.14), Pillow instalado. **GitHub Desktop, sem git de linha de comando no Windows.**
- **WSL (05/12):** Ubuntu no WSL, usuário `tera`, máquina `MainRig`. Repositório visto em `/mnt/c/Users/Tera/Documents/GitHub/BTC-Clock` (no Windows `C:\Users\Tera\Documents\GitHub\BTC-Clock`). Instalados pelo `local.sh --instalar`: git, curl, python3, pip, nodejs, npm, zopfli. **GitHub CLI (`gh`) instalado e autenticado** (o `--publicar` funcionou). Ambiente de compilação em `~/btc-clock/` (`amb` = arduino-cli + core, baixado uma vez; `fonte` = cópia do repositório; `saida`).
- **Pasta dos scripts do BTC:** `C:\Users\Tera\Downloads\Diversos\Weather clock\btc\`. Backup de 23/11 em `C:\Users\Tera\Downloads\backup_relogio_20261123_124307\` (contém segredos).
- **Repositório:** `https://github.com/AlexLucs/BTC-Clock` (público; código, compilação e releases). As sessões do Claude leem o repositório e as execuções do Actions (`gh api`), mas **não têm permissão de envio**.
- **Relógio:** rede principal, IP **`192.168.101.21`** (o mesmo nos lançadores). Reserva de DHCP no AX3S recomendada.
  - MAC `F0:08:D1:1C:1D:13`, chip id `1c1d13` (3 últimos bytes do MAC: público, não serve de segredo), flash 4 MB (id `16405e`).
  - Wi-Fi "TITAN N", salvo na configuração do SDK e na do BTC Clock.
  - **mDNS:** anuncia `http://btc-clock.local`, mas o mDNS é bloqueado na rede do Leon: usar o IP.
  - **DNS do roteador:** a 1ª consulta a `*.binance.vision` falha após ~6–7 s; por isso o firmware usa DNS próprio. Teste de 03/12 (todos responderam): 1.1.1.1 ~90 ms, Quad9 ~200 ms, NextDNS 28–153 ms, roteador 7–1002 ms. Em uso em 05/12: **Quad9**.
  - Wi-Fi conecta em ~4–8 s da partida (é o rádio procurando a rede, sem espera programada).
- **Rede:** Huawei WiFi AX3S, internet Claro com modem em bridge. A rede de convidados isola os aparelhos (só serve com o isolamento desligado). **Nunca DMZ.** Outro aparelho do Leon: `192.168.101.10`.
- **Porta USB do relógio:** só energia. Gravar/recuperar por cabo exige abrir o aparelho e ligar um USB-TTL de 3,3 V (TX, RX, GND, 3,3 V; GPIO0 no GND ao energizar).
- **Sem botão nem toque instalados.**
- **Firmware gravado:** **0.8.1 dev** (gravada pela página em 05/12 14:29). No log de 14:30, CPU trocada para 160 MHz e a Principal ficou só com BTC/BRL, com 1 gráfico de 6 h (configuração salva, gravação 70). Configuração anterior do Leon (05/12): 3 pares na Principal (BTC/BRL, ETH/BRL, XRP/BRL), 3 gráficos de 6 h, "Cada par com os gráficos dele", proteção de tela ligada, verificação de atualizações ligada. Release **latest = 0.8.0** até a 0.8.2 ser marcada; release 0.7.9 removida.
- **Recuperação (Decisão 15):** só o **Atualizador (versão mais recente)** e o **USB-TTL**.
- **Segredos expostos em 01/12:** o `eeprom.bin` do backup foi anexado por engano numa conversa (apagado, não lido). Contém a senha do Wi-Fi e a chave da OpenWeather: trocar as duas (Pendências).

## Roteiro de entrega (Decisão 26)

Cada mudança de código é entregue como **zip com só os arquivos alterados, nos caminhos do repositório** (para extrair na raiz), mais este roteiro, adaptado à versão. O Claude **não entrega `.bin`** e **não edita o `md5_esperado.txt`** (quem grava é o `local.sh --gravar-md5` no PC do Leon); pode compilar aqui só para conferir que compila. Quando a página muda, o `pagina.h` regenerado vai no zip (o `--pagina` confere que sai igual). Mudanças que exigem subir a versão sobem `FW_VERSAO` no `BTC_Clock.ino`.

1. Extrair o zip em `C:\Users\Tera\Documents\GitHub\BTC-Clock`, substituindo os arquivos.
2. Abrir o Ubuntu (menu Iniciar → "Ubuntu", ou `wsl` no PowerShell/Terminal).
3. `cd /mnt/c/Users/Tera/Documents/GitHub/BTC-Clock`
4. `bash build/local.sh --pagina --gravar-md5` → compila as duas variantes, grava os MD5 novos, deixa `out\BTC_Clock_X.bin` e `out\BTC_Clock_X_dev.bin`. Conferir "confere"/"gravado" e "tudo certo".
5. (Recomendado) Testar o `out\BTC_Clock_X_dev.bin` no relógio pela página (Atualizar firmware). Recuperação: OTA original ou USB-TTL.
6. GitHub Desktop: conferir a lista (arquivos do zip + `md5_esperado.txt` e, se mudou, `pagina.h`), commit, **Push origin**.
7. No Ubuntu: `bash build/local.sh --publicar --notas "…"` (recompila, confere, recusa se houver mudança sem commit ou commit sem push, dispara o workflow).
8. `gh -R AlexLucs/BTC-Clock run watch` até terminar (verde). A release vX nasce pre-release e refaz a `teste` (o Desenvolvimento já recebe).
9. Depois de testar, marcar como latest (a Estável passa a receber): `gh -R AlexLucs/BTC-Clock release edit vX --prerelease=false --latest` (ou pelo site: Releases → Edit).

Avisos inofensivos na saída: `SyntaxWarning: "\s"` do `elf2bin.py` do core, `refs/tags/3.1.2 … is not a commit` e "detached HEAD" na 1ª instalação do core.

## Hardware (igual na 1.0.4, 1.0.6 e 1.1.8)

| Item | Valor |
|---|---|
| MCU / flash | ESP8266, 4 MB, DIO, 40 MHz; CPU 80 ou 160 MHz |
| Tela | ST7789 240×240 IPS, HSPI 40 MHz, SCLK GPIO14, MOSI GPIO13, **SPI modo 3** |
| CS / DC / RST | GPIO15 / GPIO0 / GPIO2 (reset: alto, 5 ms, baixo, 20 ms, alto, 150 ms) |
| Luz de fundo | GPIO5, PWM **ativo em nível baixo**. BTC Clock: `1023 - 1023*brilho/100`; **no core 3.x precisa de `analogWriteRange(1023)`** |
| Botão | GPIO4, `INPUT_PULLUP` + interrupção (sem peça no aparelho) |
| Sensores | Nenhum de temperatura utilizável. O BTC Clock mede a tensão do chip (`ADC_MODE(ADC_VCC)`): 3,41–3,42 V |
| EEPROM do original | setor 0x3FB000 (4 KB); original usa só 0–511 (SSID 240–271, senha 272–335). BTC Clock: registro de partidas em 512–1023 e configuração a partir de 1024 |
| Layout da flash | 4M3M: LittleFS em 0x100000 (0x2FA000 B, blocos de 8 KB, littlefs 2.0), EEPROM 0x3FB000, RF/SDK de 0x3FC000 ao fim |
| Bootloader | eboot idêntico ao do core 3.1.x. **Reinício durante a cópia da OTA é seguro; falta de energia nela só se recupera pelo USB-TTL** |

- **Tela:** todas as 240 colunas/linhas aparecem; a moldura é que fica levemente deslocada (layout com margem de ~4 px). Com a TFT_eSPI pura, cores trocadas e contraste baixo; **o BTC Clock sempre aplica a tabela de inicialização do original** (MADCTL 0x00). Desde a 0.7.8 o BTC Clock usa driver próprio (`lcd.h`), sem TFT_eSPI.
- **Tabela do original:** 20 comandos em 0x6A610 do `SDP_V1.1.8_fixwifi.bin`: `SLPOUT`(500) · `COLMOD 55`(10) · `MADCTL 00` · `CASET 0..F0` · `RASET 0..F0` · `PORCTRL 0C 0C 00 33 33` · `GCTRL 35` · `VCOMS 1F` · `LCMCTRL 2C` · `VDVVRHEN 01` · `VRHS 12` · `VDVS 20` · `FRCTRL2 0F` · `PWCTRL1 A4 A1` · `PVGAMCTRL D0 08 11 08 0C 15 39 33 50 36 13 14 29 2D` · `NVGAMCTRL D0 08 10 08 06 06 39 44 51 0B 16 14 2F 31` · `GATECTRL 1D 00 00` · `INVON`(10) · `NORON`(10) · `DISPON`(500). Diferença decisiva para a TFT_eSPI: `LCMCTRL` 0x2C liga o XBGR.
- **Regra para qualquer driver próprio (Decisão 94):** `SPI.begin()` + `beginTransaction(modo 3)` **antes** do pulso de reset. Senão, ao ligar na tomada (CPOL em 0), uma borda a mais desloca todos os comandos e a tela fica preta (defeito do Atualizador 1.0.0/1.0.1). O `lcd.h` segue a regra.
- **Layouts de flash possíveis (core 3.1.2, analisado em 03/12):** o código vai até 1.044.464 B em todos. Em 4M3M a OTA aceita ~536 KB (atual + novo em 1 MB); em **4M2M, 4M1M ou 4M (sem área de arquivos) a OTA aceita ~1.019 KB**. A EEPROM fica em 0x3FB000 em todos. Trocar o layout faria a OTA sobrescrever o LittleFS do original (volta ao original só pelo USB-TTL com o backup). **Não adotado por enquanto** (Leon escolheu manter o 4M3M); apagar a flash **não** aumenta a RAM.

## Firmware original

- **Versões:** SDP 1.1.8 (mais completa, **não conecta** ao AX3S), SDPro 1.0.6 (conecta), SDPro 1.0.4 (comparação). Só diferem em textos, NTP, fuso e rota `/version`. SDK NONOS "2.2.2-dev(38a443e)", core Arduino ≥ 2.6.
- **Causa da falha da 1.1.8:** força `threshold.authmode = AUTH_WPA2_PSK`, recusando redes WPA2/WPA3 mistas. **Correção:** `SDP_V1.1.8_fixwifi.bin` (489.504 B, MD5 `2ba886c2a923166b58a1d54c5e4dd648`; chamadas em `0x402133e7` e `0x402133f2` trocadas por `nop`, checksum recalculado). Funciona, mas não é mais caminho de recuperação.
- **OTA original `/update_ota`:** nome do arquivo deve começar com "SDP"; confere o tamanho de flash; limite ~552.960 B; aceita imagens do core 3.1.2.
- **Imagens do core 3.x:** o checksum XOR não confere com a imagem final por causa do CRC gravado em 0x1010/0x1014 depois dele. É o esperado.
- **Segurança:** sem autenticação, `/config` entrega senha do Wi-Fi e chave da OpenWeather, OTA sem senha, HTTP, rede de configuração aberta. Nenhum envio a terceiros além da OpenWeather e do NTP.
- **LittleFS (inventário de 23/11):** 66 arquivos, 1.528 KB de 3.048 KB: interface web (o original depende dela), GIFs dos temas, ícones de clima, fontes `.vlw`. Sem fotos do usuário. **Nunca formatar** (o BTC Clock não o monta).
- **API HTTP original** (usada só pelos scripts do PC): `/photo/list` (registra os arquivos da pasta `/photo`; `total`/`used` em bytes), `/photo/upload` (sobrescreve, sem atualizar a lista), `/photo/delete` (bug: reconstrói a lista do JSON), `/photo/toggle?name=&state=` (404 fora da lista, 403 na última ativa, `state=1` exibe na hora, grava a flash), `/photo/interval`, `/theme/list|toggle|interval` (ids 0 Classic … 6 Flip Clock), `/config`, `/restart`, `/update_ota` etc. Só JPEG baseline e GIF.

## Firmware próprio BTC Clock

Lê a Binance e desenha direto na tela. Na flash grava só a OTA, a própria configuração e o registro de partidas (nunca o LittleFS nem a config de Wi-Fi do SDK). Interface web com senha. Desde a 0.7.2 verifica e, desde a 0.7.4, instala as próprias atualizações pelo GitHub. Desde a 0.7.6, outros pares da Binance. **Desde a 0.8.0, duas variantes (Estável e Desenvolvimento), que são também os canais de atualização.**

### Variantes (0.7.9; nomes e canais unificados na 0.8.0)

| | Estável | Desenvolvimento |
|---|---|---|
| Compilação | `-DESTAVEL=1` | padrão |
| Texto no binário / versão na página | "BTC Clock 0.8.2" | "BTC Clock 0.8.2 dev" |
| Arquivo na release | `BTC_Clock_x.y.z.bin` | `BTC_Clock_x.y.z_dev.bin` |
| Manifesto / release lida | `manifest.txt` na **latest** | `manifest_dev.txt` na **teste** |
| Diagnóstico (status e página), `/api/zerar` | não | sim |
| Log | só eventos, anel de 384 B | completo, 1.536 B |
| Heap | padrões do core (`UMM_INFO` + `UMM_STATS`) | `UMM_INFO` + `UMM_STATS_FULL` |
| Troca de variante pela página | não (volta manual pela `/update`) | "Passar à Estável" |
| Página: linha "Variante", dica da variante, "Última instalação" (0.8.1) | não aparecem | aparecem |
| "Última instalação" inclui gravação pela página (0.8.2) | só no log | página e log |

- **Um código só:** `DIAG` (= `!ESTAVEL`) em `if (DIAG) { … }`; `registrarD(...)` para linhas de diagnóstico do log (somem na Estável sem avaliar argumentos); `Estat<>` vazio na Estável (`estat.h`). Código novo de medição entra com `DIAG`/`registrarD` desde o começo; cada entrega compila e mede as duas variantes.
- **Mesma configuração** nas duas (`ConfigDados` igual; a opção antiga `CANAL_TESTE` fica guardada como veio, sem efeito).
- **Na Estável ficam de fora:** seções do Diagnóstico, amostras de 1 s, vigia de mínimos de memória, medição das voltas do loop e "volta longa", medida da CPU na seção Processador, 60 das 104 linhas do log (ficam 44 de eventos: partida, modo seguro, vigia, rede, senha, configuração, partidas, OTA, atualização, reinício, pedido de outro site recusado). **0.8.1:** também a linha "Variante" (com o JS que a preenche), a dica "Estável: sem o Diagnóstico…" e o texto "Última instalação: …" das Atualizações (o texto da automática continua).
- **Passagem à Estável** (só Desenvolvimento): `POST /api/instalar` com `variante=1` → RTC `ATVE` → modo atualização com `latest/manifest.txt`; aceita a mesma versão, recusa mais velha ("marque a nova como latest"). A Estável responde 409 a `variante=1`.
- **O instalador recusa** manifesto que aponte para o arquivo da outra variante (sufixo `_dev.bin`); o `assinar.py` confere que `_dev.bin` tem "… dev" e os outros não.
- **Transição para as 0.7.9 de produção** (que liam `manifest_p.txt` e só aceitavam `_P.bin`): só a release 0.8.0 tem `BTC_Clock_0.8.0_P.bin` + `manifest_p.txt` (podem ser apagados dela). **Retirada do workflow em 05/12:** as próximas releases têm só os arquivos das duas variantes.

### Compilação

- **Script `build/compilar.sh` do repositório** (`build/compilar.sh <ambiente> <sketch> <saída> [ssl] [dev|estavel]`), reproduzível: **mesmo MD5 aqui, no WSL do Leon (conferido em 05/12 com a 0.8.2) e no Actions**. Na Estável o sketch é copiado para `<ambiente>/variante_estavel/` e o build.opt troca `-DUMM_INFO=1`/`-DUMM_STATS_FULL=1` por `-DESTAVEL=1`; pasta de compilação separada (`build_BTC_Clock_estavel`). Desde a 0.7.9 o script não baixa mais a TFT_eSPI (MD5 conferido sem ela).
- **`build/local.sh` (05/12; WSL do Leon):** `bash build/local.sh [--instalar] [--pagina] [--gravar-md5] [--publicar] [--notas "…"] [--repo <pasta>]`. Copia o repositório para `~/btc-clock/fonte` por `tar` (sem `.git`, `out`, `build_*`), converte CRLF → LF só na cópia (o Git do Windows pode entregar CRLF e o MD5 mudaria), lê a versão do `FW_VERSAO`, opcionalmente regenera o `pagina.h` (copia de volta só se mudou), compila as duas variantes com o `compilar.sh` (ambiente em `~/btc-clock/amb`), confere "BTC Clock X[ dev]" + NUL em cada `.bin` e o MD5 contra o `md5_esperado.txt` (`--gravar-md5` só acrescenta linhas que faltam, mantendo o fim de linha do arquivo; MD5 diferente é erro, nunca substituído) e copia `BTC_Clock_X.bin` e `BTC_Clock_X_dev.bin` para `<repo>/out/`. `--publicar` exige conferência sem falha, nada sem commit em `firmware/`, `build/`, `.github/` e nada sem push (`git` com `safe.directory='*'`, `core.filemode=false`, `core.autocrlf=true`, `core.safecrlf=false`), e roda `gh -R AlexLucs/BTC-Clock workflow run release.yml -f versao=X -f notas=…`. Correções do dia: contagem de CRLF com `|| true` (com `pipefail`, repositório sem CRLF encerrava o script em silêncio); `core.safecrlf=false` para calar os avisos "LF will be replaced by CRLF".
- **`.gitattributes` (05/12):** `*.sh text eol=lf` (scripts do Linux sempre com LF, mesmo com o Git do Windows).
- arduino-cli 1.1.1, core esp8266 **3.1.2**. FQBN `esp8266:esp8266:generic:eesz=4M3M,FlashMode=dio,FlashFreq=40,sdk=nonosdk_190703,xtal=80,ip=lm2n,exception=disabled,ssl=all` + `--build-property "build.float="`. Cabeçalho da imagem `E9 02 02 40`.
- `build.float=` tira ~16 KB de printf/scanf de ponto flutuante: o código não usa `%f`, `strtod`/`strtof` (leitor próprio `lerNumero`) nem `sscanf` (desde a 0.7.8, `statusHttp`); não reintroduzir.
- `ip=lm2n`: lwIP enxuto (~10 KB a menos); sem `TCP_LISTEN_BACKLOG`.
- `xtal=80`: a frequência real vem da configuração; o firmware substitui `preloop_update_frequency()` (o core devolvia a CPU à compilada a cada loop). `ESP.getCpuFreqMHz()` devolve o compilado; o Diagnóstico mede contando ciclos.
- `BTC_Clock.ino.globals.h`: só `UMM_INFO` + `UMM_STATS_FULL` (desenvolvimento; definir qualquer `UMM_*` desliga os padrões do core). Renomear o `.ino` exige renomear o `globals.h`.
- Ambiente daqui: core vindo do GitHub (com `tools/get.py`); `platform.local.txt` com `runtime.tools.ctags.path` **e** `tools.ctags.path` apontando para um ctags vazio (o ctags real gera protótipos antes dos tipos; por isso funções precisam ser declaradas antes do uso). Se o arduino-cli não baixar, compilar do fonte (tag `v1.1.1`, Go, `GOPROXY=direct` com `replace` para espelhos no GitHub). Inter 4.1 em `github.com/rsms/inter/releases/download/v4.1/Inter-4.1.zip` (`extras/otf`); BearSSL do PC: `earlephilhower/bearssl-esp8266` commit `b024386`, `make CONF=Unix lib`.
- **Daqui não se alcança a Binance nem o GitHub como o relógio os vê:** cliente TLS testado contra servidores TLS 1.2 locais; página testada no Chrome (Playwright) contra `ferramentas/simulador_web.py`.
- Pilha medida com `-fstack-usage`. Caminho mais fundo: loop → WebSocket → histórico → HTTP → TLS → lwIP; quadros do firmware ~512 B (`loop` 160 B, `vigiarWs` 144 B, `noinline`). Buffers de texto desse caminho são estáticos.
- **Mapa de tamanho (0.7.5, medido no linker):** `.ino` ~110 KB, `tela.cpp` ~58 KB (fontes), BearSSL ~48 KB, SDK do Wi-Fi (`libpp`, `net80211`, `phy`, `main`, `wpa`) ~185 KB, core ~37 KB, lwIP ~36 KB. **Ganhos da 0.7.8 (medidos):** faces intermediárias do preço/variação derivadas −8.672 B, driver próprio da tela −6.192 B (−184 B de RAM), TLS só P-256 + `statusHttp` −6.128 B, sem Serial −3.824 B (−592 B de IRAM). Variante Estável (0.8.0): −18,6 KB e −2.720 B de RAM em relação à de Desenvolvimento.

### Arquivos (`firmware/BTC_Clock/` no repositório)

| Arquivo | Função |
|---|---|
| `BTC_Clock.ino` | Wi-Fi e rede de configuração, NTP, tela, Binance, pares, rodízio, configuração, senha, partidas, CPU, proteção de tela, vigia, estatísticas, web, OTA própria, atualização pelo GitHub, variantes, modo seguro |
| `BTC_Clock.ino.globals.h` | Opções de compilação (heap; a variante Estável é aplicada pelo `compilar.sh`) |
| `lcd.h` | 0.7.8: driver próprio da ST7789 (escrita direta no FIFO do SPI: janela, linhas RGB565, retângulos; tabela do original) |
| `atualizacao.cpp/.h` | Manifesto, comparação de versões, URLs, base64, verificação RSA-2048 (`atuRsa` na pilha da BearSSL) |
| `chave_publica.h` | Chave pública (impressão `fdaec416ab0659cd`), em PROGMEM |
| `graficos.h` | Vela pelo preço, ordem dos gráficos (lista livre período + par), meia-noite local, rodízio (`seqRodizio`, `MAX_SEQ`), cópia de velas entre gráficos, `MAX_GRAF` = 3 |
| `pares.h` | 0.7.6: símbolos (`normalizarSimbolo`, `infoPar` com rótulo "ETH/BRL", prefixo R$/US$/€ e inicial do logo, tabela de cotações em PROGMEM), `casasPreco`, caminho do stream combinado, par da mensagem pelo campo `s`. `MAX_PARES` = 3, `TAM_SIMBOLO` = 16 |
| `tls_enxuto.cpp/.h` | Cliente TLS próprio sobre a BearSSL do core |
| `dns_simples.cpp/.h` | Consulta/resposta DNS tipo A (envio UDP no `.ino`) |
| `estat.h` | Percentis sem guardar amostras (histograma); vazio na Estável |
| `tela.cpp/.h` | Todas as telas (Principal = espelho do `render()` do `btc_tela.py`), saída por linhas RGB565, testável no PC; `precoBR` (preço com casas); 0.7.8: redução de glifos por média de área (faces derivadas) |
| `fontes.h` / `fonte_tipos.h` | Fontes Inter 4.1 geradas (29,6 KB na 0.7.8), incluindo `RT16` (par e período do gráfico) e `PS28` (senha); `Face.esc` + tabela `ESCALAS` |
| `ws.cpp/.h` | Quadros WebSocket |
| `config.cpp/.h` | Configuração salva e registro de partidas. **Cópia idêntica no Atualizador** |
| `anel.h` | Anel do log |
| `pagina.h` | Gerado (páginas em gzip; a principal nas duas variantes, sob `#if ESTAVEL`) |
| `ferramentas/` | `pagina.html`, `pagina_ota.html` + `gerar_pagina.py`; `gerar_fontes.py` (Pillow com libraqm, `--fontes <pasta Inter-*.otf>`, reproduz o `fontes.h` byte a byte com a Inter 4.1); testes no PC (`teste_*.cpp`, vários com `extrair_*.py` que extraem trechos do `.ino`; `teste_tls.sh` e `teste_atualizacao.sh` exigem a BearSSL do core compilada para o PC, `BEARSSL=<pasta>`); `simulador_web.py`; `medir_binance.py`, `bench_binance.py` |

- **Fontes (0.7.6):** glifos em **nibbles** (alfa 4 bits; alfa 0 ou 15 seguido do comprimento − 1 em grupos de 3 bits; outro alfa = 1 pixel; cada glifo começa num byte), `GlifoDef` de 10 B (`ofs` de 16 bits). Faces com A–Z, dígitos, `/`, `,`, R$, US$ e €. **0.7.8:** só o maior tamanho do preço (PR57/PRs57) e da variação (VA74/VAs74) é gravado; PR49, PR41, VA61, VA52 e os menores são **derivados** (`esc` → `ESCALAS`: 49/57, 41/57, 61/74, 52/74), reduzidos por média de área linha a linha, sem RAM extra por glifo (sobra da escala no enchimento da `Colocado`). Imagens comparadas: praticamente iguais às faces reais.
- **Página (0.7.6):** `gerar_pagina.py` minifica com `html-minifier-terser@7.2.0` (pelo `npx`, se houver Node) e comprime com **zopfli** (`pip install zopfli`), senão faz como antes; o `pagina.h` gerado vai no repositório. **0.7.9:** gera as duas variantes; a Estável sem os trechos entre `<!--diag-->`/`<!--/diag-->` e `/*diag*/`/`/*fim*/`; recusa marca sem par. **0.8.1:** página gzip Desenvolvimento 12.165 B, Estável 11.113 B (+~1 KB pela lista de pares). O WSL do Leon gera o mesmo `pagina.h` que daqui (05/12).
- **Testes:** `teste_pares.cpp`, `teste_telas.cpp` + `extrair_telas.py`; `teste_lote`/`teste_dia` precisam de `../tela.cpp`. **0.7.8/0.8.0:** `teste_tls` com servidores P-256 e recusa limpa de servidor só X25519 (porta 9446), `teste_tls.sh` apaga o log antigo antes de esperar o servidor; `teste_instalacao` (variante: manifesto da outra variante recusado, passagem à Estável aceita a mesma versão e recusa mais velha) e `teste_verificacao` (Desenvolvimento pede `teste/manifest_dev.txt`); `teste_log` volta a compilar (0.7.9). O `teste_atualizacao` falhou 1 vez em 4 em "20 mil mutações" com o `atualizacao.cpp` inalterado (provável mutação no fim da assinatura em base64 que decodifica igual; a investigar). Simulador da página: aplica `/api/rodizio`, brilho, proteção, CPU, servidores e atualização ao status; variante pelo `ctl<porta>.json` (`estavel`). **0.8.1:** `node --check` nas duas variantes; no simulador (Chromium, Estável): linhas da variante ausentes, "Outro…" grava recente, "Adicionar" grava a lista, lista persiste após recarregar, sem erros de JS (consulta à Binance simulada). **0.8.2:** só compilação conferida (lógica da RTC não exercitada fora do relógio).

Os `_*.h` gerados pelos extratores não vão no pacote. O extrator de servidores vai até o marcador "// 0.7.2: verificação de atualização pelo GitHub" e de `escolherServidores` até "// Aplica (com conferência de faixa": código novo não pode ficar entre esses marcadores. Os extratores de instalação e verificação incluem `statusHttp`.

Repositório, fora do firmware: `firmware/md5_esperado.txt`, `build/compilar.sh`, `build/local.sh`, `.gitattributes`, `ferramentas/gerar_chave.py`, `assinar.py`, `chave_publica.pem`, `medir_github.py`, `.github/workflows/release.yml`, `.gitignore` (inclui `out/`, `met*.json` e `ctl*.json` do simulador), `README.md` (voltado ao usuário).

### Versões

**Numeração (regra do Leon, 03/12):** cada casa vai só até 9; depois de x.y.9 vem x.(y+1).0 (0.7.9 → 0.8.0, conferido). **MD5 no `md5_esperado.txt`:** linha `x.y.z` (Estável, desde a 0.8.0) e `x.y.zdev` (Desenvolvimento).

| Versão | Bytes | MD5 | Situação |
|---|---|---|---|
| 0.0.1-fase0 (`SDP_Btc_fase0.bin`) | 448.128 | `adb8156d60df05692f8ade72c4c47672` | Ponte de volta antiga |
| 0.6.8 | 484.080 | `98335dad93646372fc37c2c1b5ee32d3` | Último teste longo (18 h 20 min, estável) |
| 0.7.1 | 490.864 | `454bb6bc6dbb5b6209ed90cbb39f3a3e` | Gravada 30/11 |
| 0.7.2 | — | `edd6c4eb…` | Verificação pelo GitHub |
| 0.7.3 | — | `248df93e51b67e846d1205d22ac74758` | Primeira publicada pelo Actions |
| 0.7.4 | 508.256 | `2b41b1e97bddb3ffdad76b38092b043a` | Instalação pelo botão |
| 0.7.5 | 509.216 | `5733fdaa9cca102bc28510c070906316` | 47 h estável (03/12) |
| 0.7.6 | 513.088 | `66e4c7d24405c73321f6057f98c92377` | Instalada 03/12 |
| 0.7.7 | 518.080 | `4530bebc09cb937322c2065fcd728d17` | Publicada 04/12 |
| 0.7.8 | 493.328 | `f9bfb7c2f4c29ef1502613d2432c6a39` | Testada pelo Leon (05/12) |
| 0.7.9 / 0.7.9 P | 494.352 / 476.256 | `98a0e132…` / `53fc7d30…` | Release removida (05/12) |
| **0.8.0** (Estável) | 475.696 | `5a2de0786f90ecfffc2991c591a74c47` | **latest; testada (05/12)** |
| **0.8.0 dev** | 494.256 | `d4e546480142053a998d8c3a94c42afd` | **testada (05/12)** |
| **0.8.1** (Estável) | 476.528 | `ffbc26dcdcee6148396179a850592437` | Não publicada |
| **0.8.1 dev** | 495.232 | `1810ada50376ef3865a387c3a5012fea` | Gravada pela página (05/12); não publicada |
| **0.8.2** (Estável) | 476.656 | `686e84e02e95d93da716f813048cf64d` | MD5 igual no WSL; workflow disparado 05/12; a confirmar e marcar latest |
| **0.8.2 dev** | 495.376 | `3912c1f6bf03747047c0dc20991cd803` | MD5 igual no WSL; workflow disparado 05/12; a testar |

MD5 completos em `firmware/md5_esperado.txt`. Arquivos antigos: `SDP_Btc_faseN.bin` (até 0.4.1) e `BTC_Clock_0.x.y.bin` + `_fonte.zip`. RAM da 0.8.1 e da 0.8.2 igual à da 0.8.0 (Estável 50.400 B, Desenvolvimento 53.120 B).

**Marcos:** 0.2 WebSocket e tabela do original · 0.4.0 configuração salva, senha, rede BTC-Clock · 0.4.6 senha aleatória, CPU 80/160 · 0.5.0 TLS próprio (512 → 458 KB) · 0.5.2 DNS próprio · 0.5.3 servidores e DNS escolhíveis · 0.5.8 `desde()` · 0.5.9 buffers TLS fixos e RST · 0.6.2 8 períodos · 0.6.3 volta ativa ao preferido · 0.6.4 mínimos de memória com hora · 0.6.5 até 3 gráficos, vela pelo `miniTicker`, variação no dia · 0.6.6 página nova, lote em passos · 0.6.7 fila única na página, poda de conexões, 503 · 0.6.9 revisão de segurança, OTA própria, senha pela energia · 0.7.0 tela de acesso, recusa do mesmo firmware · 0.7.1 senha em fonte grande · 0.7.2 verificação pelo GitHub, modo seguro · 0.7.3 sondas espaçadas, Actions · 0.7.4 instalação pelo relógio · 0.7.5 instalação automática, prazo nas respostas da página · 0.7.6 até 3 pares, lista de DNS, sonda 20 s / silêncio 30 s, fontes em nibbles e página minificada · 0.7.7 até 3 pares na Principal, gráficos livres, rodízio agrupado por par, cotação inicial pelo REST, sonda ajustável, constantes para a flash · **0.7.8** −25 KB (faces derivadas, driver próprio, P-256, sem `sscanf`, sem Serial), telas da página sem "vai e volta" · **0.7.9** variante sem diagnóstico, credenciais de reserva lidas na hora, restos limpos · **0.8.0** variantes = canais Estável/Desenvolvimento, passagem só à Estável, página não sobrescreve mudanças pendentes · **0.8.1** (só página) lista de pares do menu editável, recentes, link para os pares da Binance, Estável sem as linhas da variante e da última instalação · **0.8.2** "Última instalação" também para o firmware gravado pela página; primeira publicada a partir do WSL do Leon.

### Funcionamento (0.8.0)

- **Wi-Fi:** rede da página → credenciais do SDK → EEPROM do original, 15 s cada; `AUTH_OPEN` e `wifi_station_set_config_current` (o core 3.1.2 usa `AUTH_WPA_PSK` por padrão, que não serve). **0.7.9:** as credenciais do SDK e da EEPROM do original são lidas na hora (`credencial()`), não ficam na RAM.
- **Rede de configuração "BTC-Clock"** (WPA2, mesma senha da página, `http://192.168.4.1`): liga se nada conectar na partida ou após 3 min sem Wi-Fi; tenta a rede a cada 1 min, **exceto com alguém conectado**; a tela mostra rede, senha e endereço; desliga quando o Wi-Fi volta.
- **Troca de rede pela página:** testa por até 25 s e só salva se conectar; durante o teste, "Restaurar padrão" e "Esquecer" dão 409.
- **NTP:** `200.160.0.8`, `a.st1.ntp.br`, `pool.ntp.org`; fuso `<-03>3`.
- **DNS próprio:** principal escolhido numa lista (Quad9 padrão, Cloudflare, Google, OpenDNS, AdGuard 94.140.14.14, NextDNS 45.90.28.39, **DHCP da rede** ou outro IP), só aplicado se responder, prazo de 1,5 s → **DNS do DHCP da rede** (o que o DHCP anuncia; acompanha a rede; **zerado ao cair ou trocar de rede**) → último IP que conectou. "DHCP da rede" é salvo como `dnsIp` = 0xFFFFFFFF (versões antigas leem Quad9). O principal também é o 1º DNS do lwIP (reaplicado a cada 30 s, o DHCP o troca). Nomes reconhecidos no Diagnóstico: Quad9, Cloudflare, Google, OpenDNS, AdGuard, NextDNS (45.90.28.x/30.x).
- **Pares (0.7.6/0.7.7):** tabela de até **3 símbolos** (`parSim`); a Principal tem **até 3 pares** (`princSlot`, em rodízio) e cada gráfico tem o seu (`graf[].par`). **No máximo 3 pares diferentes somando tudo.** Cada par tem cotação, variação 24 h, contagem e **abertura do dia própria**. Rótulo pela moeda da cotação no fim do símbolo (FDUSD, USDT, USDC → US$; BRL → R$; EUR → €; BTC, ETH, BNB, TRY sem prefixo); casas decimais por ~5 algarismos significativos, **mínimo 2 e máximo 6** abaixo de 10.000 (BTC/BRL sem centavos). Símbolo novo é conferido **pela página no navegador** (`data-api.binance.vision/api/v3/exchangeInfo`; se o navegador não alcançar, pergunta); o firmware confere só o formato e o limite.
- **Cotação:** WebSocket com stream combinado, um `<par>@miniTicker` por par em uso; mensagem encaminhada pelo campo `s`; uma cotação de qualquer par confirma a conexão. Servidores: `data-stream.binance.vision:443` (padrão), `stream.binance.com:9443`, `stream.binance.com:443`; preferido escolhido na página; após 3 falhas seguidas passa ao próximo; **30 min depois volta ativamente ao preferido** (uma tentativa; se falhar ou cair em < 60 s, volta à reserva). Quedas pedidas pelo próprio firmware (histórico, abertura do dia, cotação inicial, troca de período/par/CPU/telas/servidor, volta, verificação de atualização) não contam como falha. **Sonda `LIST_SUBSCRIPTIONS` após o intervalo ajustável sem confirmação (pings não contam):** começa em 20 s, sobe 10 s a cada sonda respondida sem cotação desde a anterior, até 60 s; desce 2 s a cada cotação que chega antes da metade do intervalo, até 20 s. Queda se a sonda não for respondida em 10 s ou após **30 s de silêncio** (pings a cada ~20 s). Reconexão em 1–60 s com sorteio. Na partida, espera a hora certa até 15 s antes de abrir o WebSocket.
- **Cotação inicial (0.7.7):** o `miniTicker` só manda mensagem quando o preço muda; um par em uso sem cotação pede `/api/v3/ticker/24hr?symbol=X&type=MINI` (~300 B) na conexão do histórico, antes do WebSocket. Uma tentativa por par posto em uso; falha não conta como falha da Binance.
- **Histórico das velas** (`/api/v3/klines`): servidores `api.binance.com` (padrão, CloudFront no Brasil), `api-gcp`, `data-api.binance.vision`, `api1`–`api4`; preferido escolhido na página, reservas na ordem, volta ao preferido após 30 min. **Páginas de 16 velas** (cabem no buffer de 4 KB). **Lote em passos**, um passo por volta do loop (um gráfico, uma abertura ou uma cotação inicial); gráfico com a mesma vela **e o mesmo par** de outro copia dele; o lote termina quando um passo não tem nada a buscar; o WebSocket abre na volta seguinte. Só com hora certa. Falha: novas tentativas em 30 s, 1, 2, 4… até 10 min. A configuração guarda a **posição** do servidor e do período nas listas, não o nome.
- **Gráficos:** até 3, cada um com período e par (o mesmo período com o mesmo par é recusado), mostrados do menor período para o maior (empate: a ordem escolhida), velas prontas da Binance (sem agrupar), até 2 pedidos:

  | Período | Velas | Pedidos | Rótulo |
  |---|---|---|---|
  | 1 h | 20 de 3 min | 2 | 1 H · 3 MIN |
  | 2 h | 24 de 5 min | 2 | 2 H · 5 MIN |
  | 4 h | 16 de 15 min | 1 | 4 H · 15 MIN |
  | 6 h | 24 de 15 min | 2 | 6 H · 15 MIN |
  | 12 h | 24 de 30 min | 2 | 12 H · 30 MIN |
  | 1 dia (padrão) | 24 de 1 h | 2 | 1 DIA · 1 H |
  | 3 dias | 18 de 4 h | 2 | 3 DIAS · 4 H |
  | 1 semana | 21 de 8 h | 2 | 1 SEMANA · 8 H |

  Tabela `PERIODOS` na flash (leitura por `PER(i)`). Vela em curso atualizada pelo preço do `miniTicker` do par (hora pelo campo `E`). Topo: logo (inicial da moeda base), preço e variação do período (sem o prefixo se encostar na variação); rótulo com o par antes do período ("XRP/BRL · 1 DIA · 1 H", exceto BTC/BRL; em 11 px se não couber); embaixo, horas redondas (até 1 dia) ou datas; linha tracejada no preço atual; sem MÁX/MÍN; faixa mínima do gráfico = 1 unidade da última casa do preço. Intervalos válidos na Binance: 1m, 3m, 5m, 15m, 30m, 1h, 2h, 4h, 6h, 8h, 12h, 1d, 3d, 1w, 1M.
- **Tela Principal:** espelho do `btc_tela.py`; cabeçalho com o par e a inicial no logo; prefixo da moeda (ou nenhum); tamanho fixo por quantidade de dígitos, dígitos tabulares; 2 min sem confirmação → painel âmbar e números em cinza. Rótulo "VARIAÇÃO 24H" ou, com a opção, "VARIAÇÃO dd/mm". Tamanhos menores do preço e da variação vêm das faces derivadas (0.7.8); o desenho ficou ~30% mais lento no PC nessas faces (conferir "Desenho da tela" no Diagnóstico).
- **Variação no dia:** desde 00:00 de Brasília, **por par da Principal**. Abertura pela 1ª cotação do par após 00:00 (stream aberto e cotação dele até 30 s antes da virada), pelas velas carregadas do mesmo par (vela de até 1 h começando às 00:00) ou por um pedido da vela de 1 h das 00:00. Sem a abertura, mostra a de 24 h com o rótulo "24H".
- **Rodízio:** sem intercalar: P1, P2, P3, G1, G2, G3. **"Cada par com os gráficos dele"** (Leon, 04/12): cada par da Principal seguido dos gráficos dele, com a Principal antes de cada um; par sem gráfico aparece uma vez; gráficos de par fora da Principal no fim, cada um depois da Principal do 1º par; com um par só, igual a antes (P, G1, P, G2, P, G3). Uma duração por par da Principal e uma para cada gráfico (padrões 20 s e 10 s). Gráficos desligados: sem histórico. Mudanças recomeçam a sequência.
- **Proteção de tela:** passada pelas cores na tela inteira, a cada 1–1440 min (padrão 60, desligada por padrão), **duração fixa ~10 s**; "Testar agora"; uma vez a cada 24 h a passada também procura atualizações.
- **CPU:** 80/160 MHz na página (salvar para manter); a 160 MHz o brilho fica limitado a 50%.
- **TLS próprio** (`tls_enxuto.cpp`): TLS 1.2, só `ECDHE-RSA-AES128-GCM-SHA256`, **só P-256** (0.7.8; a X25519 saiu, ~3 KB), sem renegociação; **certificado não verificado** (dado público; a integridade do firmware vem da assinatura). Contexto e buffers do nível de 4 KB fixos na RAM; pilha da BearSSL (6 KB) reservada na partida; validador alocado por último e liberado após o handshake; fechamento por RST. Buffer de recepção por endereço: 4 → 6 → 8 → 16 KB de dados (**+325 B da BearSSL**; envio 512 + 85 B), subindo direto ao nível em que o registro recusado cabe; 16 KB só com ≥ ~29 KB livres. A Binance e o servidor de arquivos do GitHub ignoram o MFLN. Erros próprios: −1 memória, −2 TCP, −3 prazo, −4 servidor fechou; 256+ alerta recebido, 512+ enviado.
- **Marcas de tempo:** instantes guardados como `millis() | 1` (0 = "nunca"); **toda conta sobre elas passa por `desde()`** (a marca pode estar 1 ms no futuro; foi a causa da queda "0 s" até a 0.5.7).
- **Vigia:** 30 min sem confirmação da Binance com Wi-Fi conectado → reinício.
- **Modo seguro:** 3 travamentos seguidos antes de 60 s → partida mínima com página própria (`/update`, log, reiniciar).
- **Log:** anel (Desenvolvimento 1,5 KB, ~25 linhas; Estável 384 B, só eventos) com hora ou `[+Ns]` antes do NTP (a página recebe com a hora convertida). No Desenvolvimento registra também mínimos de memória abaixo de 8 KB com contexto, voltas do loop acima de 3 s com a rota da página, conexões, histórico, troca de pares.
- **Memória RTC** (a partir da palavra 64; os primeiros 128 B são do eboot): partidas, reinícios pela vigia, motivo do reinício (`MR_WEB`, `MR_VIGIA`, `MR_OTA`, `MR_ATU`, `MR_GIT_BOTAO`, `MR_GIT_AUTO`), travamentos seguidos, última verificação, pedido de instalação (`ATUP`, `ATUA` da automática, **`ATVE` passagem à Estável**, 0.8.0), resultado da última instalação, dia da última tentativa automática; `RTC_N` = 27. Perde-se ao tirar da tomada.
- **"Última instalação" (`atuInstMsg`, RTC [9..24], 63 caracteres):** gravada pelo `atuMsg()` na instalação pelo GitHub ("X instalada (antes Y)", falhas) e, **desde a 0.8.2, pelo `/update`**: antes de reiniciar, o `otaFim()` grava `\x01<versão atual>` (`ATU_MSG_PAGINA`; a versão nova só é conhecida depois da partida); na partida seguinte, com motivo `MR_OTA`, vira "<nova> gravada pela página (antes <anterior>)" (sem `MR_OTA`, a marca é apagada). `atuGuardarMsg()` grava na RTC (usada pelos dois). Status `atu_inst`; log "atualização: última instalação: …" nas partidas por OTA/atualização. **Limite:** gravação por USB-TTL ou falta de energia não deixam registro (a RTC se perde ou mantém o texto anterior).
- **Serial:** removida na 0.7.8 (o relatório de travamento da ROM deve continuar saindo pela UART a 74.880 baud, não conferido).

### Página web (`http://192.168.101.21`, usuário `admin`)

- **Ordem:** barra Configuração (Salvar, Restaurar padrão, aviso de versão nova com "Instalar agora") → Telas e rodízio → Tela (brilho) → Wi-Fi → Senha → Servidores (Binance e DNS) → Processador → Proteção de tela → Log → Status (com Diagnóstico recolhível e "Zerar estatísticas", só no Desenvolvimento) → Atualizações (GitHub; Variante, só no Desenvolvimento desde a 0.8.1) → Sistema.
- **Telas e rodízio (0.7.7):** Principal com rótulos de par (logo + "BTC/BRL" + ×) e "+ Par"; gráficos em linhas "nº | período ▾ | par ▾ | ×" e "+ Gráfico"; ordem "Principal, depois os gráficos" / "Cada par com os gráficos dele"; prévia da sequência; "Pares em uso: n de 3". Cada mudança manda a lista inteira. Os gráficos do status são comparados como conjunto (o firmware os devolve na ordem da tela; a página mantém a do usuário).
- **Menu de pares (0.8.1, só página):** nos dois seletores (+ Par e par de cada gráfico): lista do menu, grupo "Recentes", "Outro…", "Editar lista…". Link **"Pares da Binance ↗"** (`binance.com/pt-BR/markets/overview`, outra aba) ao lado de "+ Par", de "+ Gráfico" e na janela de edição. **Janela "Pares do menu"** (mesmo estilo da janela da senha): chips com × para tirar; campo + "Adicionar" (formato + conferência na Binance pelo `parExiste`); recentes com ↑ (fixar na lista) e × (apagar); "Restaurar padrão" (BTCBRL, BTCUSDT, ETHBRL, XRPBRL; recentes ficam). **Guardado no `localStorage` do navegador** (`btc_pares`, `btc_recentes`; cada navegador tem a sua; sem acesso ao `localStorage`, vale só na memória da aba). Recentes = pares aceitos pelo "Outro…" fora da lista, até 5, o mais novo primeiro; escolher um recente não confere de novo na Binance. Par em uso aparece no menu mesmo fora da lista. O firmware não mudou.
- Controles valem ao mudar; salvar para manter. Todas as dicas em uma linha (reticências + `title`).
- **Pedidos:** fila única na página (1 conexão por aba, comandos na frente, comando repetido substitui o pendente, campos de número enviados 1 s após o último clique, prazo de 10 s, status a cada 3 s e log a cada 15 s por `setTimeout` encadeado). No firmware: no máximo 2 conexões esperando (as outras cortadas com RST), **503 abaixo de 6 KB de heap** (exceto reiniciar e `/update`), respostas em partes com prazo de **1,5 s por parte e 2 s no total**.
- **Status não sobrescreve mudanças pendentes (0.8.0, página toda):** o status só escreve nos controles quando, entre a saída do pedido e a resposta, não houve comando na fila ou a caminho, nenhum campo esperando o envio de 1 s e nenhum clique/tecla (`mud`, `pendCmd`, `esperando`, `r.limpo`). Causa do problema da 0.7.8/0.7.9: a resposta de um comando pedia o status, que sobrescrevia o campo durante os cliques e o envio adiado mandava o valor sobrescrito (campo terminava errado, ex.: 12 em vez de 10).
- **Pedidos de outros sites:** 403 por `Sec-Fetch-Site: cross-site` ou `Origin` diferente do `Host` (não GET), inclusive na `/update`. `curl` funciona.
- **`/update`:** OTA própria (multipart), recusa arquivo sem `E9`, grande demais ou com a mesma versão **e variante** instalada (a página procura "BTC Clock x.y.z[ dev]" seguido de 0 no arquivo; o firmware descarta arquivo idêntico, 409). Sucesso: reinício com `MR_OTA` (0.8.2: registra "Última instalação").
- **Rotas principais:** `/api/principal?pares=BTCBRL,ETHBRL` e `/api/graficos?g=1d:BTCBRL,7d:XRPBRL` (409 para mais de 3 pares diferentes, par repetido ou gráfico repetido), `/api/rodizio` (`principal`, `grafico`, `lp`, `lg`, `int`, `vd`), `/api/dns?ip=<IP>|dhcp|` (vazio = Quad9), `/api/atualizacao?verificar|liga=|auto=` (0.8.0: sem `canal`), `POST /api/instalar` (`variante=1`: passagem à Estável, só no Desenvolvimento), `/api/zerar` (só Desenvolvimento), `/api/status` (`par`, `princ`, `graf`, `cotacao` e `var_dia` do 1º par, `par_d0..2`, `estavel`, `atu_chave`, `atu_teste` = Desenvolvimento, `atu_inst`; no Desenvolvimento também o Diagnóstico, inclusive `ws_sonda_s`; `proxima_max_b` é usado pela `/update`), `/api/log`.
- **Diagnóstico (só Desenvolvimento):** unidade no valor; ordem agora · P50 · extremos. Seções Memória, Binance, TLS, DNS, Desempenho, Alimentação, Rede, Sistema, Flash.

### Senha

- **Aleatória por aparelho**, formato `xxxx-xxxx-xxxx` (31 símbolos sem confundíveis, ~59 bits, gerador de hardware). A mesma para página, OTA e rede BTC-Clock. **Nenhuma senha escrita em firmware algum.**
- Gerada no primeiro uso, no "Restaurar padrão" e pelo botão (só vale se for salva). Gerada pela página: janela com "Copiar" e "Continuar com a senha nova". Gerada sem ninguém ver: **tela de acesso** (IP, `admin`, senha em 28 px) até o primeiro login ou 15 min, repetida a cada partida.
- **Esqueceu a senha:** ligar, esperar o "B", tirar da tomada antes de 10 s e ligar de novo → senha na tela por 1 min (só partida pela energia; registro de partidas na flash). Ou 3 min sem Wi-Fi: a tela da rede BTC-Clock mostra a senha.
- Escolhida pelo usuário: 8–32 caracteres visíveis, sem espaço, que caibam inteiros na tela.
- **Restaurar padrão:** apaga a configuração do BTC Clock (preservando os 512 B do original), esquece a rede, cria e salva senha nova (mostrada na página e na tela); configuração volta a BTC/BRL, 1 gráfico de 1 dia.

### Configuração salva

- **12 posições de 256 B a partir do byte 1024** do setor 0x3FB000, com assinatura "SDPB", versão (**continua 1**), tamanho e CRC-32; vale a de maior sequência. Cada "Salvar" usa a próxima posição; cheias as 12, lê os 512 B do original, apaga o setor (alocando tudo **antes**), regrava e confere os 512 B e grava na posição 0. Gravação cortada = vale a anterior.
- **Registro de partidas (bytes 512–1023):** 1 byte por partida, gravado sem apagar (`0xFF` livre, `0x7F` começou, `0x3F` passou de 10 s); 512 partidas por apagamento.
- **Conteúdo (`ConfigDados`, 228 B; reserva de 12 B):** telas e durações, período (o mais curto), `graficos` (bits), brilho, proteção de tela, senha, rede (texto puro), horas de gravação e da troca de Wi-Fi, `cpuMhz`, `senhaNaoVista`, `dnsIp` (0xFFFFFFFF = DHCP da rede), `wsServidor`, `histServidor`, `opcoes` (`VAR_DIA` 1, `INTERCALAR` 2, `SEM_VERIFICAR` 4, `ATU_AUTO` 8, `CANAL_TESTE` 16, este sem efeito desde a 0.8.0); 0.7.6: `pares[3][16]`, `parPrincipal`, `parPeriodos`; 0.7.7: `telasV`, `princ[3]`, `grafPer[3]`, `grafPar[3]`. Ao salvar, grava também o formato da 0.7.6, para quem voltar. Configurações de versões anteriores continuam valendo. **A mesma nas duas variantes.** **O Atualizador lê este formato** (só senha e rede): copiar o `config.h` novo para ele. A lista do menu de pares (0.8.1) **não** fica aqui (fica no navegador).
- Grava no "Salvar", na troca/geração de senha, no "Restaurar", quando uma rede nova conecta, no primeiro login com senha não vista e quando o registro de partidas enche. O login sozinho não grava.
- Log conta posições a partir de 0; status a partir de 1.
- Se o firmware original voltar e salvar, ele apaga o setor: o BTC Clock volta aos padrões.

### Atualização pelo GitHub

- **Publicação (Actions):** **Run workflow** (`versao`, `notas`) ou tag `v*.*.*`. Recusa versão existente ("A release vX já existe"); **compila as duas variantes** (`compilar.sh … estavel` e `… dev`); confere "BTC Clock X" / "BTC Clock X dev" em cada `.bin` e os **MD5 contra `md5_esperado.txt`** (linhas `X` e `Xdev`); assina `manifest.txt` (Estável) e `manifest_dev.txt` (Desenvolvimento) com o segredo **`BTC_CLOCK_CHAVE`** e confere; publica os dois `.bin`, os manifestos e o fonte na release **vX (pre-release)** e refaz a release **`teste`**. **A Estável só recebe uma versão depois que o Leon a marca como "latest"** (Edit → desmarcar pre-release, ou `gh release edit vX --prerelease=false --latest`). O GitHub Desktop não apaga nem reenvia tags e **não roda workflows**: o disparo é pelo `local.sh --publicar` (gh no WSL; usado desde a 0.8.2) ou pelo site (Actions → Release → Run workflow). Fluxo completo em "Roteiro de entrega". Chave do cache do ambiente: `amb-cli1.1.1-esp8266-3.1.2-v2`.
- **04/12, 0.7.7:** a execução #6 publicou tudo e travou na limpeza do fim; se repetir, atualizar as ações do workflow (Node 20).
- **Chave:** `chave_privada.txt` só no PC do Leon e no segredo do Actions, **nunca no repositório nem em conversas**. `gerar_chave.py` recusa sobrescrever; `assinar.py --conferir` confere; `assinar.py` deduz a variante pelo nome do arquivo (`_dev.bin`).
- **Endereços:** Estável `…/releases/latest/download/manifest.txt` (arquivo `…/releases/download/vX/BTC_Clock_X.bin`); Desenvolvimento `…/releases/download/teste/manifest_dev.txt` (arquivo na `teste`).
- **Manifesto** (`produto`, `versao`, `tamanho`, `sha256`, `arquivo`, `config`, `publicado`, `notas`, `assinatura`; até 1.024 B): RSA-2048 PKCS#1 v1.5 SHA-256 sobre os bytes anteriores à assinatura, conferido com a chave embutida. O relógio recusa `arquivo` da outra variante.
- **Verificação:** a cada 24 h na passada da proteção de tela (ou em momento sorteado se ela estiver desligada) ou pelo botão "Verificar agora"; fecha o WebSocket durante ela. Heap mínimo medido: 8,3–8,7 KB.
- **Instalação:** "Instalar agora" grava o pedido na RTC e reinicia; em **modo atualização** (só Wi-Fi e tela), baixa e confere o manifesto, baixa o `.bin` **por Range em pedaços de 2 KB** (link vencido → pede de novo), grava, **confere o SHA-256 relendo a flash** e só então `Update.end()`. **Qualquer falha antes disso volta ao firmware atual, intacto.** Resultado na RTC, no log e na página.
- **Automática (opção, desligada por padrão):** instala entre **02:00 e 05:00**, **no máximo uma tentativa por dia**, só se couber na OTA. Ainda não exercitada.
- **Sem pular versões:** cada entrega sobe só o último número (com a regra das casas até 9).
- **Medições (`medir_github.py`, 01/12):** `github.com` aceita MFLN, certificado RSA-4096, 302 com ~5,8 KB de cabeçalho; o servidor de arquivos (Fastly) ignora o MFLN mas responde Range com registros que cabem (pedaços de 2–4 KB; maior registro 4.146 B no aparelho). API do GitHub não usada pelo relógio (exige User-Agent, 60 pedidos/h).

### Regras de tamanho da OTA

- Firmware atual + novo, arredondados a 4 KB, cabem em 1.048.576 B (equilíbrio ~520 KB). Com a 0.8.0 Estável gravada (475.696 B), o próximo pode ter até ~569 KB; com a de Desenvolvimento (494.256 B), ~552 KB. A instalação pelo GitHub segue a mesma regra. O layout 4M (OTA de ~1 MB) é o caminho se faltar espaço.
- **Ponte para firmware grande:** com o Atualizador 1.0.3 gravado, até **782.336 B**.

### Memória RAM (medida pelo linker e no aparelho)

- **Distribuição (0.7.6):** SDK do Wi-Fi e lwIP ~24 KB (fixos); TLS 8,4 KB (`g_ibuf` 4,4 KB, `g_sc` 3,4 KB, `g_obuf` 0,6 KB); cena do desenho 2,2 KB (`cena` 1,6 KB + `rets` 0,6 KB); log 1,5 KB; velas dos 3 gráficos 1,45 KB; constantes do nosso código na RAM ~3,5 KB.
- **"Variables and constants in RAM":** 0.7.5 53.668 B · 0.7.6 54.104 B · 0.7.7 53.588 B · 0.7.8 53.320 B · **0.8.0 Desenvolvimento 53.120 B · Estável 50.400 B** (estatísticas 1.052 B, log 1.152 B, rotas 54 B, credenciais 196 B nas duas) · 0.8.1 e 0.8.2 iguais à 0.8.0.
- **Técnicas avaliadas (03/12):** 1) constantes para a flash (feita); 2) log num anel na flash (~1,4 KB, precisa do layout 4M); 3) velas em 16 bits (~0,7 KB); 4) cena menor (~0,8 KB). 2–4 não adotadas. Não feitos na variante Estável (opcionais): mensagens longas para a página como códigos (~280 B), `testeSsid/testePass` fora da RAM fixa (98 B).

### Medições de referência

- **Estado típico (0.6.3–0.6.8, testes de 18–27 h):** heap livre P50 ~17–19 KB, mínimo real 11,2–11,8 KB, fragmentação P50 ~10% (máx 19–25%), pilha mínima ~1.376–1.476 B, 0 pedidos recusados, todas as sondas respondidas, WebSocket por 15–18 h sem queda, sinal P50 −37 dBm, tensão 3,41–3,42 V, DNS pelo Quad9 (P50 ~50 ms).
- **0.7.5 (47 h, 03/12):** heap mínimo 9,8 KB (handshake), P50 15,8 KB, fragmentação máx 20%, pilha 1.504 B, 402 sondas todas respondidas, maior silêncio 15 s, WebSocket 1 dia sem queda, tráfego 375 KB/h.
- **0.7.6 (49 min, 03/12):** heap mínimo **7,7 KB**, P50 13,8 KB, fragmentação máx 19%, pilha 1.376 B, volta mais longa 5,45 s, lote de 3 gráficos + abertura em 5,2 s, handshake do WS 2,3 s (máx 4,8 s), tráfego 385 KB/h.
- **0.7.7 (9 h 55 min, 04/12, 3 pares, 3 gráficos de 6 h):** heap mínimo 9,8 KB (verificação de atualização), P50 15,8 KB, fragmentação máx 21%, pilha 1.296 B, 0 pedidos recusados, WebSocket 6 h 55 min sem queda, maior silêncio 17 s, handshake do WS ~2,0 s, histórico 3 gráficos/72 velas/6 pedidos em ~4,3 s (volta longa 4,64 s), tráfego 790 KB/h (3 pares), DNS Quad9 P50 88 ms, sinal P50 −33 dBm.
- **0.8.1 dev (8 min, 05/12, 1 par, 1 gráfico de 6 h, 160 MHz):** heap mínimo 11,3 KB, P50 14,8 KB, fragmentação máx 15%, pilha 1.664 B, desenho P50 32 ms (máx 194 ms), handshake do WS 1,68–2,05 s, histórico 1,87 s, DNS Quad9 P50 92 ms, sinal P50 −39 dBm.
- **Tempos:** handshake WebSocket ~2,0–2,3 s (servidores no Japão); histórico pelo `api.binance.com` ~1,5–1,9 s; desenho P50 53–61 ms (máx ~357 ms) a 80 MHz; volta do loop P50 72–144 µs.
- **Benchmark (25/11):** `api.binance.com` ~405 ms no PC (Brasil); demais ~1,03 s (Japão). Quad9 é o DNS mais rápido e entrega o melhor IP do `api.binance.com`. Respostas do histórico: ~171 B por vela + ~0,9 KB de cabeçalho num registro só.

## Firmware mínimo de atualização (SDP_Atualizador)

Só grava outro firmware, com o menor tamanho possível. Usos: **ponte para firmwares grandes** e **um dos dois caminhos de recuperação**.

- **Atual: 1.0.3** (265.632 B, MD5 `098445b1a5053f3033268813925a7b5b`). **1.0.0** (MD5 `ccaaef3ef360d5bdeedc7495639aad9c`) **contém senha fixa: não publicar nem gravar**; 1.0.0/1.0.1 têm a tela preta ao religar.
- Arquivos `SDP_Atualizador_1.0.x.bin` e `_fonte.zip`. Compilação igual ao BTC Clock, mas `ip=lm2n` e `ssl=basic`, só `ESP8266WiFi` e `SPI`, sem Serial e sem `printf`.
- Grava **só a OTA**; usa a senha e a rede salvas pelo BTC Clock (via `config.cpp`); sem configuração válida, senha aleatória por partida, só na tela. Wi-Fi: rede do BTC Clock, do SDK e da EEPROM do original, em rodízio; após 30 s sem Wi-Fi cria a rede BTC-Clock.
- Tela com driver próprio (fonte bitmap 10×18, sem acentos): versão, rede, IP, `admin` e senha; andamento da gravação.
- HTTP mínimo: `GET /` (página), `POST /update` com o `.bin` em bruto (`curl -u admin:<senha> --data-binary @arquivo.bin http://<IP>/update`), recusa do mesmo firmware (409), pedidos de outros sites (403), `GET /reboot`.

## Scripts do PC (só para o firmware original; perderam prioridade)

| Arquivo | Função |
|---|---|
| `btc_relogio.py` | Cotação pela Binance REST, gera e envia `btc.gif` pela API original, ativa o tema Photo, restaura tudo ao sair. Depende de `btc_tela.py` e `btc_recursos.py` |
| `btc_tela.py` | Desenha as telas 240×240 (Pillow): `render` (logo "B" + "BTC/BRL", variação P7, preço D5 sem centavos) e `render_falha`. Fontes Inter na pasta |
| `btc_recursos.py` | Monitor de recursos (script, PC, gravações no relógio), CSV opcional. **A pasta tem a 1ª versão; a com relatórios alinhados ao relógio falta copiar** |
| `relogio.ps1` | Lançador; sem argumentos usa `192.168.101.21 --exclusivo -i 60` |
| `Start-BtcRelogio-Minimizado.vbs` | Lançador minimizado; sem argumentos usa `192.168.101.21 --exclusivo -i 60 -m 300 --monitor-csv recursos.csv`. **Salvar em ANSI, nunca UTF-8 com BOM** |
| `relogio_windows.ico`, `Inter-Bold/ExtraBold/SemiBold.otf` | Ícone e fontes (**Inter 4.1**, `extras/otf/`; também usadas pelo `gerar_fontes.py`) |
| `backup_relogio.py` | Copia e confere tudo pelo firmware de backup (`SDP_diag_backup`) |
| `medir_binance.py`, `bench_binance.py`, `medir_github.py` | Medições na rede do Leon (também no repositório) |

- `btc_relogio.py`: opções `-i` (padrão 10 s), `-t`, `-f gif|jpg`, `-r` (renovação e prazo da tela de falha, 300 s), `--exclusivo`, `--uma-vez`, `--restaurar`, `-m`/`--monitor-csv` (ativam a pausa ao sair). Teclas Q/Esc/Ctrl+Q sair, R relatório. Instância única (mutex). Estado em `btc_relogio_estado.json` enquanto o relógio está alterado. Com `-i 60` gera ~120 gravações/hora na flash.
- Os padrões dos dois lançadores são diferentes por escolha do Leon; o IP está repetido nos dois.
- **Firmware de backup** (`SDP_diag_backup.bin`, 391.168 B, MD5 `251d6a0d8f0a1c1736991829253d5c3e`): somente leitura, `admin`/`backup1234`, rede "SWC-Backup" (WPA2), usado em 23/11 e removido.

## Backup de 23/11

- Tudo conferido por MD5: 66 arquivos e a flash inteira (`flash_completa.bin`, MD5 `4e802731b826396f84f7d44d80b4542d`), mais recortes `littlefs.bin`, `eeprom.bin`, `sdk_rf_wifi.bin`. Na `flash_completa.bin`, a área do programa é o firmware de backup.
- **Contém segredos:** não mandar em conversas. Conferência no PC: `Get-FileHash -Algorithm MD5 <arquivo>`.
- Recuperação total: USB-TTL gravando a `flash_completa.bin` em 0x0 (ou a `littlefs.bin` em 0x100000).

## Decisões vigentes

1. **Firmware próprio** (23/11) no lugar da imagem enviada pela API; core 3.1.2, SDK `nonosdk_190703`, layout 4M3M, `AUTH_OPEN`, tabela de inicialização do original sempre, sem telas de teste.
2. **Rede:** relógio na rede principal (ou de convidados com isolamento desligado). **DMZ e exposição à internet proibidas.**
3. **Regras para qualquer firmware próprio:** nunca formatar nem montar o LittleFS; não gravar a EEPROM do original nem o Wi-Fi do SDK; senha em todas as rotas e na OTA; rede de emergência sempre WPA2; nenhuma senha escrita no firmware.
4. **Escopo (Leon):** telas Principal (até 3 pares) e até 3 Gráficos (velas, período e par livres) em rodízio, do menor para o maior, sem identificador "1/3"; uma duração para a Principal e uma para os gráficos; Principal entre os gráficos opcional (agrupada por par); diagnóstico e falhas só pela web; indicador de atraso na tela; tamanho fixo por dígitos e dígitos tabulares; visual P7/D5 sem centavos para o BTC/BRL.
5. **Cotação só por WebSocket `miniTicker`** (stream combinado por par), vela em curso pelo preço; histórico por HTTP em páginas de 16 velas; cotação inicial por REST (`ticker/24hr` MINI); uma conexão TLS por vez.
6. **Cliente TLS próprio** sem alterar o core; certificado não verificado (Binance: dado público; GitHub: integridade pela assinatura). Buffer por endereço, subindo só quando necessário. **Só P-256** (0.7.8).
7. **DNS próprio** (principal escolhido numa lista → DHCP da rede → último IP), servidores e DNS preferidos escolhidos na página, ordem pelo benchmark, volta ao preferido após 30 min. O nome é "DHCP da rede" (não "roteador").
8. **Memória:** buffers TLS fixos, RST, buffers de texto estáticos no caminho mais fundo, pilha da BearSSL reservada, contas de tempo por `desde()`, constantes em PROGMEM, credenciais de reserva lidas na hora, medir antes de corrigir.
9. **Configuração no setor da EEPROM**, 12 posições, apagamento a cada 12 gravações; campos novos só na reserva, sem mudar a versão do registro.
10. **CPU a 80 MHz** (Leon; confirmado em 05/12); a 160 MHz brilho limitado a 50%. (Na 0.8.1 dev, em 05/12 14:30, a CPU foi posta e salva a 160 MHz: confirmar com o Leon se é teste ou nova escolha.)
11. **Senha aleatória por aparelho**; senha na tela pela energia (um desligamento antes de 10 s, 1 min); tela de acesso com `admin` em minúsculas; derivar do chip id foi descartado.
12. **Revisão externa de 30/11:** aceitos senha só se salva, gravações conferidas, 409 durante teste de Wi-Fi, alocação antes de apagar o setor e bloqueio de pedidos de outros sites. **Descartados:** HTTPS, tudo em POST, verificar certificados, validar `Sec-WebSocket-Accept`, parser HTTP mais rígido, dividir o `.ino` em módulos.
13. **Página:** um pedido por vez, campos de número com 1 s de espera, 503 abaixo de 6 KB, no máximo 2 conexões esperando, prazo nas respostas em partes, keep-alive padrão do core, dicas em uma linha; telas com rótulos de par e linhas de gráfico; **o status nunca sobrescreve controles com mudança pendente** (0.8.0).
14. **Mesmo firmware não é regravado**, então **cada entrega sobe a versão**, sem pular números; **cada casa vai até 9** (depois de x.y.9 vem x.(y+1).0).
15. **Recuperação só pelo Atualizador (mais recente) e pelo USB-TTL** (01/12).
16. **Atualização pelo GitHub feita pelo relógio** (01/12): repositório público, assinatura por segredo do Actions, verificação ligada por padrão, automática desligada por padrão (02:00–05:00, uma tentativa por dia), aviso e "Instalar agora" no topo da página, verificação na passada da proteção, modo seguro, publicação pelo Run workflow com releases nascendo pre-release.
17. **README voltado ao usuário final** (01/12): parte de um relógio já com BTC Clock 0.7+; a parte técnica fica neste context.md. Atualizado para a 0.8.0 em 05/12 (variantes, troca de variante, Diagnóstico só no Desenvolvimento).
18. **Pares da Binance** (03–04/12): até 3 diferentes no total; US$ para USDT/USDC/FDUSD; mínimo de 2 casas abaixo de 10.000; conferência do símbolo pelo navegador; gráfico repetido (mesmo período e par) recusado.
19. **Sonda ajustável** (04/12): 20 s a 60 s pelo ritmo das cotações; silêncio 30 s; prazo 10 s.
20. **Compactação** (03/12): fontes em nibbles, página minificada + zopfli. Descartados: trocar o `ESP8266WebServer` por HTTP próprio, LTO. Layout 4M3M mantido (4M analisado, não adotado).
21. **Tamanho (0.7.8, 05/12):** faces intermediárias derivadas da maior por média de área; driver próprio da tela (`lcd.h`, sem TFT_eSPI); TLS só P-256; `statusHttp` no lugar do `sscanf`; sem Serial. **Senha ampliada da TX15 descartada** (borrada e cortava senhas longas): a `PS28` continua.
22. **Variantes = canais (0.7.9/0.8.0, Leon):** **Estável** (sem Diagnóstico, log de eventos, release latest) e **Desenvolvimento** (tudo, release teste); um código só (`ESTAVEL`, `DIAG`, `registrarD`); mesma configuração; sem seletor de canal; a página só oferece passar do Desenvolvimento à Estável; a volta é manual pela `/update`.
23. **Arquivos e manifestos:** `BTC_Clock_X.bin` + `manifest.txt` (Estável), `BTC_Clock_X_dev.bin` + `manifest_dev.txt` (Desenvolvimento); o relógio e o `assinar.py` recusam cruzar variantes; MD5 esperados `X` e `Xdev`. Sem arquivos de transição a partir da próxima release (05/12).
24. **Lista de pares do menu (0.8.1, Leon, 05/12):** editável pela página e guardada **no `localStorage` do navegador** (por navegador), junto com até 5 recentes do "Outro…"; o firmware e a configuração salva não mudam. Link para a lista de mercados da Binance (o `exchangeInfo` em JSON foi descartado como link). Visual aprovado antes da implementação. **Na Estável a página não mostra a variante nem a última instalação** (só o Desenvolvimento).
25. **"Última instalação" (0.8.2, Leon, 05/12):** no Desenvolvimento mostra também o firmware gravado pela página (`/update`), completado na partida seguinte com a versão nova; na Estável continua fora da página (só no log). Gravação por USB-TTL não é registrada.
26. **Entregas e compilação no PC do Leon (05/12, Leon):** a cada mudança de código, o Claude entrega **só os arquivos alterados do repositório** (zip com os caminhos, para extrair na raiz) e o **roteiro completo** (abrir o Ubuntu, `cd`, `local.sh --pagina --gravar-md5`, teste opcional, commit/push no GitHub Desktop, `local.sh --publicar`, `gh run watch`, marcar latest). **Sem `.bin` e sem editar o `md5_esperado.txt`**; compilar aqui só para conferir. Compilação local pelo `build/local.sh` no WSL (mesmo MD5 do Actions); publicação pelo `--publicar` (gh).

**Alternativas avaliadas e não adotadas (resumo):** fontes `.vlw` do LittleFS (lentas), configuração em arquivo do LittleFS, segundo heap na IRAM, firmware compilado a 160 MHz, streams de velas, histórico periódico para trocar velas pelas oficiais (oferecido), OTA comprimida, `ip=lm2f` para a fila do lwIP, gancho `addHook` para a origem, RTC para contar partidas, fonte grande com todos os caracteres, lembrar canal/BSSID no Atualizador, TFT_eSPI no Atualizador, aceitar "Admin" no login, repositório separado para releases, API do GitHub, outro computador intermediando a atualização, Termux/app Android para os scripts, `exchangeInfo` pelo relógio (resposta grande demais), conferir símbolo pelo firmware (exigiria fechar o WebSocket), senha desenhada pela TX15 ampliada, troca de variante nos dois sentidos pela página e seletor de canal separado da variante (0.7.9, substituídos na 0.8.0), lista de pares do menu guardada no relógio (0.8.1: exigiria campo novo na configuração e rota nova), `.bin` compilados pelo Claude a cada entrega (substituídos pela compilação no WSL, 05/12).

## Pendências

- [ ] **Confirmar a execução do workflow da 0.8.2** (`gh -R AlexLucs/BTC-Clock run list --workflow=release.yml`): release v0.8.2 (pre-release) e `teste` refeita; depois de testar, marcar latest (`gh -R AlexLucs/BTC-Clock release edit v0.8.2 --prerelease=false --latest`).
- [ ] **Enviar ao repositório o `build/local.sh` com `core.safecrlf=false`** (entregue em 05/12; cala os avisos "LF will be replaced by CRLF" do `--publicar`).
- [ ] **Testar a 0.8.2 dev:** gravar pela página (ou instalar pela `teste`) e conferir "0.8.2 dev gravada pela página (antes 0.8.1 dev)" (ou "0.8.2 instalada …") em Atualizações e no log.
- [ ] **Testar a lista de pares (0.8.1/0.8.2) no relógio e no navegador do Windows:** menu "+ Par" e par dos gráficos (lista, Recentes, Outro…, Editar lista…), janela "Pares do menu" (adicionar com conferência na Binance, tirar, ↑ fixar, Restaurar padrão), persistência após recarregar, link da Binance; na Estável, ausência da linha "Variante", da dica e de "Última instalação".
- [ ] **Confirmar a CPU:** a 0.8.1 dev está salva a 160 MHz (05/12 14:30); a Decisão 10 diz 80 MHz.
- [ ] **Enviar ao repositório** o `release.yml` e o `assinar.py` sem a transição (entregues em 05/12), se ainda não foram. Opcional: apagar `BTC_Clock_0.8.0_P.bin` e `manifest_p.txt` da release 0.8.0.
- [ ] **Enviar o README atualizado ao repositório** (entregue em 05/12). Ele cita o `SDP_Atualizador` como recuperação, mas o Atualizador não está publicado: publicar numa release ou ajustar o texto. Opcional: citar a lista de pares editável (0.8.1).
- [ ] **Teste longo da 0.8.x** na variante de Desenvolvimento (a Estável não tem Diagnóstico): horas com a página fechada, passando por uma verificação diária; heap mínimo e hora, menor bloco, fragmentação, pilha mínima (atenção abaixo de ~700 B; menor visto 1.280 B), voltas longas, "Desenho da tela" (faces derivadas), handshake só com P-256, silêncio, tráfego, sondas.
- [ ] **Testar a instalação automática:** opção ligada e salva, publicar uma versão e conferir o log na manhã seguinte.
- [ ] **Trocar a senha do Wi-Fi e a chave da OpenWeather**; depois configurar a rede nova pela página do BTC Clock.
- [ ] **Atualizar as ações do workflow** (aviso do Node 20; a execução #6 da 0.7.7 travou na limpeza).
- [ ] **Atualizador:** copiar o `config.h` atual; **confirmar a 1.0.3 tirando da tomada e religando 2–3 vezes** (se a tela ficar preta, não gravar por ele; voltar ao BTC Clock pela página dele).
- [ ] **Conferir o backup** (`Get-FileHash`; `flash_completa.bin` = `4E802731B826396F84F7D44D80B4542D`) antes de qualquer mudança de layout da flash.
- [ ] Investigar a falha ocasional do `teste_atualizacao` (mutações).
- [ ] Se aparecer "memória: … novo" no log (abaixo de 8 KB, Desenvolvimento), mandar log e Diagnóstico. O mínimo de 1,8 KB da 0.6.2 nunca se repetiu.
- [ ] Testar no aparelho: ~20 cliques rápidos e 3–4 abas na página; 4 h com o 6 h do mesmo par (cópia sem pedido); volta ao preferido do WebSocket (forçar bloqueando `data-stream.binance.vision` no controle de sites do AX3S, nunca DMZ); rede BTC-Clock com o roteador desligado; "Restaurar padrão" (depois refazer e salvar a configuração do Leon).
- [ ] Se aparecer "WS: abrindo antes do histórico" no log, mandar a linha.
- [ ] (Recomendado) Reserva de DHCP para `192.168.101.21` (MAC `F0:08:D1:1C:1D:13`).
- [ ] Scripts do PC (baixa prioridade): copiar o `btc_recursos.py` alinhado; testar a tela de falha, fechar a janela, partida com o relógio desligado e o `relogio.ps1` revisado; monitoração longa.
- [ ] (Opcionais oferecidos) layout 4M + log persistente na flash (técnica 2); velas em 16 bits e cena menor (técnicas 3 e 4); mensagens da página como códigos e `testeSsid/testePass` fora da RAM fixa; histórico periódico para velas oficiais; igualar a numeração da posição da configuração no log e no status; luz de fundo por sigma-delta; velas de 6 h/diárias alinhadas a Brasília; trocar NTPs reserva da 1.1.8; verificar se `github.com/JUZIPi-tech/SD_PRO` tem código-fonte.
