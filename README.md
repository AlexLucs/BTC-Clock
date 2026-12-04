# BTC Clock

Firmware próprio para o Smart Weather Clock (ESP8266, tela ST7789 240×240): cotação do BTC em reais (Binance) e gráficos de velas; até 3 pares da Binance ao mesmo tempo (desde a 0.7.7, até 3 na tela Principal e gráficos livres de período e par).

## Estrutura

| Pasta | Conteúdo |
|---|---|
| `firmware/BTC_Clock/` | Código do firmware |
| `firmware/md5_esperado.txt` | `versão md5` do build conferido; o Actions recusa publicar se o MD5 for diferente |
| `ferramentas/` | `assinar.py`, `gerar_chave.py`, `chave_publica.pem`, medições |
| `build/compilar.sh` | Compilação com o ambiente fixado (arduino-cli 1.1.1, core esp8266 3.1.2, TFT_eSPI V2.5.43) |
| `.github/workflows/release.yml` | Publica a release ao receber uma tag `vX.Y.Z` |

## Publicar uma versão

```
git tag -a v0.7.3 -m "Resumo de uma linha (vai para as notas do manifesto)"
git push origin v0.7.3
```

O Actions publica `v0.7.3` como **pré-release** e atualiza a release `teste` (canal de teste).
Depois de testada, liberar no canal estável: editar a release, desmarcar *pre-release* e marcar *latest*.

Endereços lidos pelo relógio:
- estável: `https://github.com/AlexLucs/BTC-Clock/releases/latest/download/manifest.txt`
- teste: `https://github.com/AlexLucs/BTC-Clock/releases/download/teste/manifest.txt`

## Segurança

O manifesto é assinado (RSA-2048, PKCS#1 v1.5, SHA-256) com o segredo `BTC_CLOCK_CHAVE`; o relógio só grava um firmware cujo manifesto confira com a chave pública embutida nele.
A chave privada não fica no repositório.
