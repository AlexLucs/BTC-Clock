"""0.7.4: extrai do BTC_Clock.ino a instalação (lerLinha, lerBytes, atuByte, atuCabecalho, atuErroP,
atuRedirecionar, atuCaminhoBin, atuPedaco, atuReler, instalar) para _instalacao.h. Uso: py extrair_instalacao.py"""
import os
d = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(d, "..", "BTC_Clock.ino"), encoding="utf-8").read()
def func(cab):
    i = src.index(cab); j = src.index("\n}\n", i) + 3; return src[i:j]
nomes = ["static int statusHttp(", "static int lerLinha(", "static bool lerBytes(", "static int atuByte(", "static int atuCabecalho(",
         "static bool atuErroP(", "static void atuDescartarCorpo(", "static bool atuRedirecionar(", "static void atuCaminhoBin(", "static int atuPedaco(",
         "static bool atuReler(", "static bool instalar("]
open(os.path.join(d, "_instalacao.h"), "w", encoding="utf-8").write("// gerado por extrair_instalacao.py\n" + "\n".join(func(n) for n in nomes))
print("ok:", len(nomes), "funções")
