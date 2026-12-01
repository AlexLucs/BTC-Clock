#!/bin/sh
# 0.7.2: teste do atualizacao.cpp. BEARSSL = bearssl-esp8266 (b024386) compilada com "make CONF=Unix lib";
# FERR = pasta com gerar_chave.py e assinar.py (padrão: ../../../ferramentas do repositório).
set -e
AQUI=$(cd "$(dirname "$0")" && pwd)
FERR=${FERR:-$AQUI/../../../ferramentas}
T=$(mktemp -d)
mkdir -p "$T/a" "$T/b"
python3 "$FERR/gerar_chave.py" --pasta "$T/a" >/dev/null
python3 "$FERR/gerar_chave.py" --pasta "$T/b" >/dev/null
python3 -c "import os;b=bytearray(os.urandom(490000));b[0]=0xE9;b[777:793]=b'BTC Clock 0.7.3\0';open('$T/f.bin','wb').write(b)"
python3 "$FERR/assinar.py" "$T/f.bin" --versao 0.7.3 --arquivo BTC_Clock_0.7.3.bin --notas "Notas: ação e acentuação" --chave "$T/a/chave_privada.txt" -o "$T/bom.txt" >/dev/null
python3 "$FERR/assinar.py" "$T/f.bin" --versao 0.7.3 --arquivo BTC_Clock_0.7.3.bin --notas "Notas: ação e acentuação" --chave "$T/b/chave_privada.txt" -o "$T/outra.txt" >/dev/null
g++ -O1 -g ${SAN:-} -DTESTE_PC -I"$T/a" -I"$BEARSSL/inc" "$AQUI/teste_atualizacao.cpp" "$AQUI/../atualizacao.cpp" "$BEARSSL/build/libbearssl.a" -o "$T/t"
"$T/t" "$T/bom.txt" "$T/outra.txt"
