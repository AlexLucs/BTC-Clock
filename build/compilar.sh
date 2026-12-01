#!/usr/bin/env bash
# compilar.sh - compila um sketch do relógio com o ambiente fixado do projeto.
# Usado pelo GitHub Actions e para conferir builds (deve dar o mesmo MD5).
#
# Uso: build/compilar.sh <pasta do ambiente> <pasta do sketch> <pasta de saída> [ssl]
#   ssl: "all" (BTC Clock, padrão) ou "basic" (Atualizador)
#
# Ambiente fixado (não mudar sem rever a reprodutibilidade):
#   arduino-cli 1.1.1 · core esp8266 3.1.2 (do GitHub, com get.py) · TFT_eSPI V2.5.43
set -euo pipefail

AMB="$(mkdir -p "$1" && cd "$1" && pwd)"
SKETCH="$(cd "$2" && pwd)"
SAIDA="$(mkdir -p "$3" && cd "$3" && pwd)"
SSL="${4:-all}"

CLI_VER=1.1.1
CORE_TAG=3.1.2
TFT_TAG=V2.5.43

HW="$AMB/user/hardware/esp8266com/esp8266"
LIBS="$AMB/user/libraries"
CLI="$AMB/arduino-cli"

if [ ! -x "$CLI" ]; then
  echo "== arduino-cli $CLI_VER"
  curl -fsSL "https://github.com/arduino/arduino-cli/releases/download/v${CLI_VER}/arduino-cli_${CLI_VER}_Linux_64bit.tar.gz" \
    | tar -xz -C "$AMB" arduino-cli
fi

if [ ! -f "$HW/platform.txt" ]; then
  echo "== core esp8266 $CORE_TAG"
  mkdir -p "$(dirname "$HW")"
  git clone -q --depth 1 --branch "$CORE_TAG" https://github.com/esp8266/Arduino.git "$HW"
  git -C "$HW" submodule update -q --init --depth 1 tools/esptool tools/pyserial
  (cd "$HW/tools" && python3 get.py >/dev/null)
fi

if [ ! -d "$LIBS/TFT_eSPI" ]; then
  echo "== TFT_eSPI $TFT_TAG"
  mkdir -p "$LIBS"
  git clone -q --depth 1 --branch "$TFT_TAG" https://github.com/Bodmer/TFT_eSPI.git "$LIBS/TFT_eSPI"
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

FQBN="esp8266com:esp8266:generic:eesz=4M3M,FlashMode=dio,FlashFreq=40,sdk=nonosdk_190703,xtal=80,ip=lm2n,exception=disabled,ssl=$SSL"
echo "== compilando $(basename "$SKETCH") ($FQBN)"
"$CLI" --config-file "$AMB/cli.yaml" compile --fqbn "$FQBN" \
  --build-property "build.float=" \
  --build-path "$AMB/build_$(basename "$SKETCH")" \
  --output-dir "$SAIDA" "$SKETCH"

BIN="$SAIDA/$(basename "$SKETCH").ino.bin"
echo "== $BIN: $(stat -c %s "$BIN") B · MD5 $(md5sum "$BIN" | cut -d' ' -f1)"
