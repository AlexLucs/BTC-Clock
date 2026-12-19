#!/usr/bin/env bash
# local.sh - compila as duas variantes do BTC Clock no Ubuntu (WSL), com o mesmo ambiente do GitHub Actions,
# confere versão e MD5 e deixa tudo pronto para o Run workflow.
#
# Uso (no Ubuntu do WSL):
#   bash build/local.sh [opções]      (na pasta do repositório, em /mnt/c/...)
#
# Opções:
#   --instalar     instala o que falta (apt: git curl python3 python3-pip nodejs npm build-essential openssl; pip: zopfli). Pede sudo.
#   --pagina       regenera o pagina.h (html-minifier-terser + zopfli) e o copia de volta ao repositório
#   --testes       roda antes todos os testes automáticos (build/testes.sh; os mesmos do workflow)
#   --gravar-md5   acrescenta ao firmware/md5_esperado.txt as linhas "X <md5>" e "Xdev <md5>" (se ainda não houver)
#   --publicar     depois de tudo conferido, dispara o workflow no GitHub (precisa do gh: sudo apt install gh;
#                  gh auth login). Só use depois do commit e push pelo GitHub Desktop.
#   --notas "txt"  notas da release (com --publicar)
#   --repo <pasta> repositório (padrão: a pasta acima deste script)
#
# O que faz:
#   1. copia o repositório para ~/btc-clock/fonte (disco do Linux: bem mais rápido que /mnt/c) e converte
#      CRLF -> LF (o Git do Windows pode entregar os arquivos com CRLF; o Actions compila com LF e o MD5 muda)
#   2. (--pagina) regenera o pagina.h
#   3. compila Estável e Desenvolvimento com build/compilar.sh (ambiente em ~/btc-clock/amb, baixado só na 1ª vez)
#   4. confere "BTC Clock X" / "BTC Clock X dev" nos .bin e o MD5 contra o md5_esperado.txt
#   5. copia BTC_Clock_X.bin e BTC_Clock_X_dev.bin para <repo>/out/ (pasta ignorada pelo Git)
set -euo pipefail

REPO="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
INSTALAR=0; PAGINA=0; GRAVAR=0; PUBLICAR=0; TESTES=0; NOTAS=""
while [ $# -gt 0 ]; do
  case "$1" in
    --instalar) INSTALAR=1 ;;
    --pagina) PAGINA=1 ;;
    --testes) TESTES=1 ;;
    --gravar-md5) GRAVAR=1 ;;
    --publicar) PUBLICAR=1 ;;
    --notas) NOTAS="$2"; shift ;;
    --repo) REPO="$(cd "$2" && pwd)"; shift ;;
    *) echo "opção desconhecida: $1"; exit 2 ;;
  esac
  shift
done

BASE="$HOME/btc-clock"
FONTE="$BASE/fonte"; AMB="$BASE/amb"; SAI="$BASE/saida"
ok()   { printf '\033[32m%s\033[0m\n' "$*"; }
aviso(){ printf '\033[33m%s\033[0m\n' "$*"; }
erro() { printf '\033[31m%s\033[0m\n' "$*"; exit 1; }

# --- dependências ---------------------------------------------------------------------------------------------
if [ $INSTALAR = 1 ]; then
  sudo apt-get update -q
  sudo apt-get install -y -q git curl python3 python3-pip nodejs npm build-essential openssl
  python3 -c "import zopfli" 2>/dev/null || pip3 install --user --break-system-packages zopfli \
    || pip3 install --user zopfli
fi
for c in git curl tar python3 md5sum; do command -v $c >/dev/null || erro "falta '$c': rode com --instalar"; done
if [ $PAGINA = 1 ]; then
  command -v npx >/dev/null || erro "falta o Node (npx) para o --pagina: rode com --instalar"
  python3 -c "import zopfli" 2>/dev/null || erro "falta o zopfli (pip) para o --pagina: rode com --instalar"
fi
[ -f "$REPO/build/compilar.sh" ] || erro "repositório não encontrado em $REPO"

# --- 1. cópia com LF ------------------------------------------------------------------------------------------
echo "== copiando $REPO -> $FONTE"
mkdir -p "$FONTE" "$SAI"
rm -rf "$FONTE"; mkdir -p "$FONTE"
tar -C "$REPO" --exclude=./.git --exclude=./out --exclude='./build_*' -cf - . | tar -C "$FONTE" -xf -
CR=$(grep -rlI $'\r' "$FONTE" --include='*.ino' --include='*.h' --include='*.cpp' --include='*.c' \
     --include='*.sh' --include='*.py' --include='*.txt' --include='*.html' --include='*.yml' 2>/dev/null | wc -l || true)
if [ "$CR" -gt 0 ]; then
  aviso "   $CR arquivo(s) com CRLF convertidos para LF (só na cópia)"
  grep -rlI $'\r' "$FONTE" --include='*.ino' --include='*.h' --include='*.cpp' --include='*.c' \
     --include='*.sh' --include='*.py' --include='*.txt' --include='*.html' --include='*.yml' \
     | xargs -d '\n' sed -i 's/\r$//'
fi

SK="$FONTE/firmware/BTC_Clock"
VER=$(sed -n 's/^#define FW_VERSAO "\(.*\)".*/\1/p' "$SK/BTC_Clock.ino")
[ -n "$VER" ] || erro "FW_VERSAO não encontrado no BTC_Clock.ino"
ok "== versão $VER"

# --- 2. página ------------------------------------------------------------------------------------------------
if [ $PAGINA = 1 ]; then
  echo "== gerando pagina.h"
  (cd "$SK/ferramentas" && python3 gerar_pagina.py)
  if cmp -s "$SK/pagina.h" <(sed 's/\r$//' "$REPO/firmware/BTC_Clock/pagina.h"); then
    ok "   pagina.h igual ao do repositório"
  else
    cp "$SK/pagina.h" "$REPO/firmware/BTC_Clock/pagina.h"
    aviso "   pagina.h mudou: copiado para o repositório (aparece no GitHub Desktop)"
  fi
fi

# --- testes (--testes) ----------------------------------------------------------------------------------------
if [ $TESTES = 1 ]; then bash "$FONTE/build/testes.sh" "$BASE/testes" || erro "testes com falha: nada compilado"; fi

# --- 3. compilação --------------------------------------------------------------------------------------------
rm -f "$SAI"/*.bin
bash "$FONTE/build/compilar.sh" "$AMB" "$SK" "$SAI/estavel" all estavel
bash "$FONTE/build/compilar.sh" "$AMB" "$SK" "$SAI/dev" all dev
mkdir -p "$REPO/out"
cp "$SAI/estavel/BTC_Clock.ino.bin" "$SAI/BTC_Clock_$VER.bin"
cp "$SAI/dev/BTC_Clock.ino.bin" "$SAI/BTC_Clock_${VER}_dev.bin"

# --- 4. conferência -------------------------------------------------------------------------------------------
MD5F="$REPO/firmware/md5_esperado.txt"
FALHA=0
conferir() {   # <bin> <texto da versão> <chave>
  local b="$1" txt="$2" ch="$3" md5 esp
  python3 -c 'import sys; sys.exit(0 if sys.argv[2].encode()+b"\0" in open(sys.argv[1],"rb").read() else 1)' "$b" "$txt" \
    || { printf '\033[31m   sem "%s" em %s\033[0m\n' "$txt" "$(basename "$b")"; FALHA=1; }
  md5=$(md5sum "$b" | cut -d' ' -f1)
  esp=$(sed 's/\r$//' "$MD5F" 2>/dev/null | awk -v k="$ch" '$1==k{print $2}')
  printf '   %-28s %8s B  %s  ' "$(basename "$b")" "$(stat -c %s "$b")" "$md5"
  if [ -z "$esp" ]; then
    if [ $GRAVAR = 1 ]; then
      # mantém o fim de linha que o arquivo já usa
      if grep -q $'\r' "$MD5F"; then printf '%s %s\r\n' "$ch" "$md5" >> "$MD5F"; else printf '%s %s\n' "$ch" "$md5" >> "$MD5F"; fi
      aviso "gravado no md5_esperado.txt"
    else aviso "sem MD5 esperado (use --gravar-md5)"; FALHA=1; fi
  elif [ "$esp" = "$md5" ]; then ok "confere"
  else printf '\033[31mDIFERENTE do esperado (%s)\033[0m\n' "$esp"; FALHA=1; fi
}
echo "== conferência"
conferir "$SAI/BTC_Clock_$VER.bin" "BTC Clock $VER" "$VER"
conferir "$SAI/BTC_Clock_${VER}_dev.bin" "BTC Clock $VER dev" "${VER}dev"
cp "$SAI/BTC_Clock_$VER.bin" "$SAI/BTC_Clock_${VER}_dev.bin" "$REPO/out/"
ok "== .bin copiados para $REPO/out/"

# --- 5. publicação --------------------------------------------------------------------------------------------
if [ $PUBLICAR = 1 ]; then
  [ $FALHA = 0 ] || erro "não publicado: há diferença na conferência"
  command -v gh >/dev/null || erro "falta o gh: sudo apt install gh && gh auth login"
  G=(git -C "$REPO" -c safe.directory='*' -c core.filemode=false -c core.autocrlf=true -c core.safecrlf=false)
  "${G[@]}" diff --quiet HEAD -- firmware build .github \
    || erro "há mudanças sem commit em firmware/, build/ ou .github/: faça commit e push no GitHub Desktop antes"
  "${G[@]}" fetch -q origin || aviso "   não consegui atualizar o origin; conferindo com o que já se sabe dele"
  [ "$("${G[@]}" rev-list --count '@{u}..HEAD' 2>/dev/null || echo 1)" = 0 ] \
    || erro "há commit sem push: faça o Push origin no GitHub Desktop antes"
  gh -R AlexLucs/BTC-Clock workflow run release.yml -f versao="$VER" -f notas="${NOTAS:-BTC Clock $VER}"
  ok "== workflow disparado; acompanhe com: gh -R AlexLucs/BTC-Clock run watch"
fi
[ $FALHA = 0 ] && ok "== tudo certo" || aviso "== terminou com avisos (veja acima)"
