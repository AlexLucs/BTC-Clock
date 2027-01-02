#!/usr/bin/env bash
# testes.sh - roda no Linux (WSL e GitHub Actions) todos os testes automáticos do BTC Clock. Sai com erro se algum falhar.
#
# Uso: build/testes.sh [pasta de trabalho]     (padrão: ~/btc-clock/testes)
# Precisa de: g++, make, git, python3, openssl. A BearSSL (a mesma do core 3.1.2) é baixada e compilada na 1ª vez.
# Trabalha numa cópia do firmware: não deixa arquivos gerados no repositório.
set -euo pipefail

REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
T="${1:-$HOME/btc-clock/testes}"
BEARSSL_COMMIT=b024386

for c in g++ make git python3 openssl; do command -v $c >/dev/null || { echo "falta '$c' (sudo apt install build-essential git python3 openssl)"; exit 1; }; done
mkdir -p "$T"; T="$(cd "$T" && pwd)"
export BEARSSL="$T/bearssl-$BEARSSL_COMMIT"
if [ ! -f "$BEARSSL/build/libbearssl.a" ]; then
  echo "== BearSSL $BEARSSL_COMMIT"
  rm -rf "$BEARSSL"
  git clone -q https://github.com/earlephilhower/bearssl-esp8266.git "$BEARSSL"
  git -C "$BEARSSL" checkout -q "$BEARSSL_COMMIT"
  make -j"$(nproc)" -C "$BEARSSL" CONF=Unix lib >/dev/null 2>&1 || { echo "a BearSSL não compilou"; exit 1; }
fi

rm -rf "$T/copia"; mkdir -p "$T/copia"
cp -r "$REPO/firmware" "$REPO/ferramentas" "$T/copia/"
cd "$T/copia/firmware/BTC_Clock/ferramentas"
for e in extrair_*.py; do python3 "$e" >/dev/null || { echo "extrator falhou: $e"; exit 1; }; done

FALHAS=0
resultado() {   # <nome> <código de saída> <arquivo com a saída>
  if [ "$2" = 0 ]; then printf '  %-22s ok\n' "$1"
  else printf '  %-22s FALHOU (%s)\n' "$1" "$2"; tail -n 25 "$3"; FALHAS=$((FALHAS + 1)); fi
}
rodar() {       # <nome> <fontes e opções extras do g++...>
  local n="$1" r=0; shift
  g++ -std=c++17 -w -I.. "$n.cpp" "$@" -o "t_$n" >"$n.log" 2>&1 && timeout 300 "./t_$n" >"$n.log" 2>&1 || r=$?
  resultado "$n" "$r" "$n.log"
}
roteiro() { local r=0; bash "$1.sh" >"$1.log" 2>&1 || r=$?; resultado "$1" "$r" "$1.log"; }

echo "== testes"
for n in teste_anel teste_config teste_dns teste_envio teste_estat teste_graficos teste_log teste_podar teste_queda teste_semana \
         teste_servidores teste_velas teste_vigia teste_ws; do
  case $n in
    teste_dns) rodar $n ../dns_simples.cpp ;;
    teste_ws) rodar $n ../ws.cpp ;;
    *) rodar $n ;;
  esac
done
for n in teste_dia teste_lote teste_pares teste_sistema teste_telas; do rodar $n ../tela.cpp; done
rodar teste_texto_longo -g -fsanitize=address ../tela.cpp
SSL_PC=(-DTESTE_PC "-I$BEARSSL/inc" ../atualizacao.cpp "$BEARSSL/build/libbearssl.a")
rodar teste_instalacao "${SSL_PC[@]}"
rodar teste_verificacao "${SSL_PC[@]}"
roteiro teste_atualizacao
roteiro teste_tls

[ "$FALHAS" = 0 ] || { echo "== $FALHAS teste(s) com falha"; exit 1; }
echo "== todos os testes passaram"
