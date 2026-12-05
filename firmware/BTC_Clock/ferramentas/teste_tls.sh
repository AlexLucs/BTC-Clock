#!/bin/sh
# Teste do TLS enxuto no PC (Linux). BEARSSL = pasta do bearssl-esp8266 (commit b024386, o do core 3.1.2)
# compilado com "make CONF=Unix lib".
set -e
AQUI=$(cd "$(dirname "$0")" && pwd)
mkdir -p /tmp/brinc && ln -sfn "$BEARSSL/inc" /tmp/brinc/bearssl
g++ -O1 -DTESTE_PC -I"$AQUI/.." -I/tmp/brinc "$AQUI/teste_tls.cpp" "$AQUI/../tls_enxuto.cpp" "$BEARSSL/build/libbearssl.a" -o /tmp/teste_tls
rm -f /tmp/servidor_tls.log   # 0.7.8: um "pronto" de execução anterior fazia o teste começar cedo
python3 "$AQUI/servidor_tls_teste.py" > /tmp/servidor_tls.log 2>&1 & S=$!
# 0.7.2: espera o "pronto" (as chaves RSA-4096 demoram) e não prende a saída do terminal
for i in $(seq 1 90); do grep -q pronto /tmp/servidor_tls.log && break; sleep 1; done
/tmp/teste_tls; R=$?
kill $S
exit $R
