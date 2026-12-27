#!/usr/bin/env python3
"""0.6.4: extrai do BTC_Clock.ino duracao, textoHora, horaEvento, registrarP e o corpo do /api/log (hora certa nas
linhas de antes do NTP) e o texto da proteção de tela para _log.h, usado por teste_log.cpp.
Uso: py extrair_log.py ; g++ -std=c++17 teste_log.cpp -o teste_log ; ./teste_log"""
import os
import re
aqui = os.path.dirname(os.path.abspath(__file__))
s = open(os.path.join(aqui, "..", "BTC_Clock.ino"), encoding="utf-8").read()
def func(sig):
    i = s.index(sig); j = s.index("\n}\n", i); return s[i:j + 3]
li = s.index("  logAnel.percorrerLinhas(lin, sizeof lin, [](char* p, size_t k) {"); lj = s.index("  });\n", li) + 6
pi = s.index("  if (protLiga) {\n    // 0.6.4"); pj = s.index("  } else {", pi)
partes = ["// Gerado por extrair_log.py a partir do BTC_Clock.ino. Não editar.\n",
          func("static void duracao(uint32_t s, char* out, size_t n) {"),
          func("static void textoHora(uint32_t t, char* out, size_t n) {"),
          func("static void horaEvento(uint32_t t, uint32_t ms, char* out, size_t n) {"),
          func("static uint32_t carimboAgora(bool& parede) {"),
          func("static void carimboTxt(uint32_t v, bool parede, char* out, size_t n) {"),
          func("static void carimbo(char* out, size_t n) {"),
          func("static void registrarP(PGM_P fmt, ...) {"),
          "static void apiLogCorpo() {\n" + re.search(r"  static char lin\[\d+\];[^\n]*\n(?=  logAnel)", s).group(0) + s[li:lj] + "}\n",
          "static void protecaoTxt() {\n" + s[pi:pj] + "  }\n}\n"]
open(os.path.join(aqui, "_log.h"), "w", encoding="utf-8", newline="\n").write("".join(partes))
print("_log.h gerado")
