#!/usr/bin/env bash
# compilar.sh - compila um sketch do relógio com o ambiente fixado do projeto.
# Usado pelo GitHub Actions e para conferir builds (deve dar o mesmo MD5).
#
# Uso: build/compilar.sh <pasta do ambiente> <pasta do sketch> <pasta de saída> [ssl] [variante]
#   ssl: "all" (BTC Clock, padrão) ou "basic" (Atualizador)
#   variante (0.7.9; 0.8.0: nomes): "dev" (Desenvolvimento, padrão) ou "estavel". Na Estável o sketch é copiado
#   para <ambiente>/variante_estavel/ e as opções do build.opt (no <sketch>.ino.globals.h) trocam
#   UMM_INFO/UMM_STATS_FULL por -DESTAVEL=1
#   (o heap volta aos padrões do core). Mesmo caminho sempre: o MD5 continua reproduzível.
#
# Ambiente fixado (não mudar sem rever a reprodutibilidade):
#   arduino-cli 1.1.1 · core esp8266 3.1.2 (do GitHub, com get.py). 0.7.9: sem TFT_eSPI (driver próprio desde a 0.7.8)
set -euo pipefail

AMB="$(mkdir -p "$1" && cd "$1" && pwd)"
SKETCH="$(cd "$2" && pwd)"
SAIDA="$(mkdir -p "$3" && cd "$3" && pwd)"
SSL="${4:-all}"
VARIANTE="${5:-dev}"

CLI_VER=1.1.1
CLI_SHA256=2b807add5c3a518861bfd4d3e78de9e02b0a2723df3d90386df2200a767349c4   # do 1.1.1-checksums.txt oficial
CORE_TAG=3.1.2

HW="$AMB/user/hardware/esp8266com/esp8266"
CLI="$AMB/arduino-cli"

if [ ! -x "$CLI" ]; then
  echo "== arduino-cli $CLI_VER"
  curl -fsSL "https://github.com/arduino/arduino-cli/releases/download/v${CLI_VER}/arduino-cli_${CLI_VER}_Linux_64bit.tar.gz" \
    -o "$AMB/cli.tar.gz"
  echo "$CLI_SHA256  $AMB/cli.tar.gz" | sha256sum -c --quiet - || { rm -f "$AMB/cli.tar.gz"; echo "arduino-cli baixado não confere"; exit 1; }
  tar -xz -C "$AMB" -f "$AMB/cli.tar.gz" arduino-cli
  rm -f "$AMB/cli.tar.gz"
fi

if [ ! -f "$HW/platform.txt" ]; then
  echo "== core esp8266 $CORE_TAG"
  mkdir -p "$(dirname "$HW")"
  git clone -q --depth 1 --branch "$CORE_TAG" https://github.com/esp8266/Arduino.git "$HW"
  git -C "$HW" submodule update -q --init --depth 1 tools/esptool tools/pyserial
  (cd "$HW/tools" && python3 get.py >/dev/null)
fi

# ctags vazio: o código declara as funções antes do uso. O arduino-cli baixa o ctags de verdade quando
# consegue (no GitHub Actions consegue) e os protótipos que ele gera ficam antes dos tipos: erro de
# compilação. Os dois caminhos apontam para o vazio, com ou sem o ctags baixado.
mkdir -p "$AMB/ctags"
printf '#!/bin/sh\nexit 0\n' > "$AMB/ctags/ctags"; chmod +x "$AMB/ctags/ctags"
printf 'runtime.tools.ctags.path=%s\ntools.ctags.path=%s\n' "$AMB/ctags" "$AMB/ctags" > "$HW/platform.local.txt"

cat > "$AMB/cli.yaml" <<EOF
directories:
  data: $AMB/data
  downloads: $AMB/downloads
  user: $AMB/user
EOF

if [ "$VARIANTE" = "estavel" ]; then
  NOME="$(basename "$SKETCH")"
  rm -rf "$AMB/variante_estavel"; mkdir -p "$AMB/variante_estavel"
  cp -r "$SKETCH" "$AMB/variante_estavel/$NOME"
  SKETCH="$AMB/variante_estavel/$NOME"
  G="$SKETCH/$NOME.ino.globals.h"
  grep -q -- "-DUMM_STATS_FULL=1" "$G" || { echo "build.opt sem UMM_STATS_FULL: variante estavel não aplicada"; exit 1; }
  sed -i -e '/^-DUMM_INFO=1$/d' -e 's/^-DUMM_STATS_FULL=1$/-DESTAVEL=1/' "$G"
elif [ "$VARIANTE" != "dev" ]; then
  echo "variante desconhecida: $VARIANTE (dev ou estavel)"; exit 1
fi

FQBN="esp8266com:esp8266:generic:eesz=4M3M,FlashMode=dio,FlashFreq=40,sdk=nonosdk_190703,xtal=80,ip=lm2n,exception=disabled,ssl=$SSL"
echo "== compilando $(basename "$SKETCH") [$VARIANTE] ($FQBN)"
"$CLI" --config-file "$AMB/cli.yaml" compile --fqbn "$FQBN" \
  --build-property "build.float=" \
  --build-path "$AMB/build_$(basename "$SKETCH")$([ "$VARIANTE" = estavel ] && echo _estavel)" \
  --output-dir "$SAIDA" "$SKETCH"

BIN="$SAIDA/$(basename "$SKETCH").ino.bin"
echo "== $BIN: $(stat -c %s "$BIN") B · MD5 $(md5sum "$BIN" | cut -d' ' -f1)"
