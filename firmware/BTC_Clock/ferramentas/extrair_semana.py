#!/usr/bin/env python3
"""Extrai do BTC_Clock.ino a semana da verificação, a volta depois da falta de energia e a instalação automática
para _semana.h, usado por teste_semana.cpp.
Uso: py extrair_semana.py ; g++ -std=c++17 -I.. teste_semana.cpp -o teste_semana ; ./teste_semana"""
import os
aqui = os.path.dirname(os.path.abspath(__file__))
s = open(os.path.join(aqui, "..", "BTC_Clock.ino"), encoding="utf-8").read()
def func(sig):
    i = s.index(sig); return s[i:s.index("\n}\n", i) + 3]
def linha(ini):
    i = s.index(ini); return s[i:s.index("\n", i) + 1]
partes = ["// Gerado por extrair_semana.py a partir do BTC_Clock.ino. Não editar.\n",
          linha("enum AtuEstado"), linha("#define FUSO_S"), linha("#define ATU_INTERVALO_S"), linha("#define ATU_REPETIR_MS"),
          linha("#define ATU_PRIMEIRA_MS"), linha("#define ATU_AUTO_H0"), linha("#define ATU_AUTO_H1"),
          "static AtuEstado atuEstado = AT_NUNCA;\n",
          func("static bool atuDevida("), func("static void lerVerificacaoSalva("), func("static void vigiarAutomatica(")]
open(os.path.join(aqui, "_semana.h"), "w", encoding="utf-8", newline="\n").write("\n".join(partes))
print("_semana.h gerado")
