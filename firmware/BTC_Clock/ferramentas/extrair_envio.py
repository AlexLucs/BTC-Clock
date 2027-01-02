#!/usr/bin/env python3
"""Extrai do BTC_Clock.ino o envio das respostas em partes para _envio.h, usado por teste_envio.cpp.
Uso: py extrair_envio.py ; g++ -std=c++17 -I.. teste_envio.cpp -o teste_envio ; ./teste_envio"""
import os
aqui = os.path.dirname(os.path.abspath(__file__))
s = open(os.path.join(aqui, "..", "BTC_Clock.ino"), encoding="utf-8").read()
def trecho(ini, fim):
    i = s.index(ini); return s[i:s.index(fim, i)]
partes = ["// Gerado por extrair_envio.py a partir do BTC_Clock.ino. Não editar.\n",
          trecho("#define WEB_PARTE_MS", "TlsEnxuto tls;"),
          trecho("static bool webEscrever(", "struct EnvioJson {")]
open(os.path.join(aqui, "_envio.h"), "w", encoding="utf-8", newline="\n").write("\n".join(partes))
print("_envio.h gerado")
