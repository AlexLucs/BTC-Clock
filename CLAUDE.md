# BTC Clock

Firmware de um relógio de mesa (ESP8266) que mostra o preço do Bitcoin. Responda em português do Brasil.

## Onde fica cada coisa
| Preciso de | Lugar |
|---|---|
| Programa principal e `FW_VERSAO` | `firmware/BTC_Clock/BTC_Clock.ino` |
| Desenho na tela, gráficos | `tela.cpp`, `graficos.h`, `lcd.h` (mesma pasta) |
| Configuração, atualização, DNS | `config.cpp`, `atualizacao.cpp`, `dns_simples.cpp` |
| Página de configuração | `firmware/BTC_Clock/ferramentas/pagina.html` |
| Testes, simulador e geradores | `firmware/BTC_Clock/ferramentas/` |
| Compilar e testar | `build/`; o uso está no começo de cada `.sh` |
| O que mudou em cada versão | `HISTORICO.md`, a mais nova no topo |
| Como o usuário usa | `README.md` |

## Regras
- `pagina.h` é gerado: mude o `pagina.html` e rode `gerar_pagina.py` (ou `build/local.sh --pagina`).
- Testes no Linux: `bash build/testes.sh`. O que só dá para conferir no relógio, diga.
- Há duas variantes, Estável e Desenvolvimento: confira o efeito da mudança nas duas.
- Não mude o ambiente fixado em `build/compilar.sh` sem rever a reprodutibilidade (o MD5 precisa bater).
- Publicar, criar tag ou usar `--publicar` só com aprovação do usuário.
- Repositório público: nunca grave chave privada, senha, rede Wi-Fi ou dados pessoais.

## Economia de contexto
- O `.ino` tem mais de 4.500 linhas: ache a função com `grep -n` e leia só o trecho.
- Não abra `pagina.h`, `fontes.h` nem `licencas/`: são gerados ou de terceiros.
- No `HISTORICO.md`, leia só a versão em questão.
- Saída de teste ou compilação: filtre antes; mostre só as falhas e o resumo.
- Não acompanhe pull request automaticamente sem pedido.
