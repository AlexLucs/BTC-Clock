"""Extrai do BTC_Clock.ino os trechos testados por teste_velas.cpp (gera _extraido.h).

Uso: py extrair_trechos.py   e depois   g++ -O2 -I.. teste_velas.cpp -o teste_velas
"""
import os

AQUI = os.path.dirname(os.path.abspath(__file__))
s = open(os.path.join(AQUI, "..", "BTC_Clock.ino"), encoding="utf-8").read()
c0 = s.index("static double lerNumero(")
c1 = s.index("}\n", s.index("static bool campoNumero(")) + 2
a = s.index("static void acumular(")
z0 = s.index("struct Acumulo {")
z1 = s.index("\n", z0) + 1
b = s.index("static const char* hostHistAtual")
with open(os.path.join(AQUI, "_extraido.h"), "w", encoding="utf-8") as f:
    f.write("// Gerado por extrair_trechos.py a partir do BTC_Clock.ino\n" + s[z0:z1] + s[c0:c1] + "\n" + s[a:b])
print("_extraido.h gerado")
