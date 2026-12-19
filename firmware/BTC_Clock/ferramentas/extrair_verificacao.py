"""0.7.2: extrai do BTC_Clock.ino o que o teste_verificacao.cpp usa (lerLinha, lerBytes, atuByte,
atuCabecalho, atuErroP, atuBuscar) para _verificacao.h. Uso: py extrair_verificacao.py"""
import os, re
d = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(d, "..", "BTC_Clock.ino"), encoding="utf-8").read()
def func(cab):
    i = src.index(cab)
    j = src.index("\n}\n", i) + 3
    return src[i:j]
partes = [func("static int statusHttp("), func("static int lerLinha("), func("static bool lerBytes("), func("static int atuByte("),
          func("static int atuCabecalho("), func("static bool atuErroP("), func("static void atuDescartarCorpo("), func("static bool atuRedirecionar("), func("static bool atuBuscar(")]
open(os.path.join(d, "_verificacao.h"), "w", encoding="utf-8").write("// gerado por extrair_verificacao.py\n" + "\n".join(partes))
print("ok:", len(partes), "funções")
