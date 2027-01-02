#!/usr/bin/env python3
"""Extrai do BTC_Clock.ino o que vai ao log numa queda da internet (DNS, resposta do WebSocket, queda e volta,
volta longa, rodízio) e a hora do pior sinal para _queda.h, usado por teste_queda.cpp.
Uso: py extrair_queda.py ; g++ -std=c++17 -I.. teste_queda.cpp -o teste_queda ; ./teste_queda"""
import os
aqui = os.path.dirname(os.path.abspath(__file__))
s = open(os.path.join(aqui, "..", "BTC_Clock.ino"), encoding="utf-8").read()
def func(sig):
    i = s.index(sig); return s[i:s.index("\n}\n", i) + 3]
def trecho(ini, fim):
    i = s.index(ini); return s[i:s.index(fim, i)]
partes = ["// Gerado por extrair_queda.py a partir do BTC_Clock.ino. Não editar.\n",
          trecho("enum : uint8_t { MV_WEB", "\n") + "\n",
          trecho("struct ServidorWs {", "#define LIMITE_ATRASO_S"),
          trecho("static uint8_t  servidorWs = 0;", "static uint8_t  hostHist = 0;"),
          func("static uint32_t carimboAgora("), func("static void carimboTxt("), func("static void carimbo("), func("static void registrarP("),
          func("static void contextoTxt(").replace('"%S"', '"%s"'),   # no PC, %S é texto largo
          func("static void erroP("), func("static void duracao(uint32_t s, char* out, size_t n) {"),
          trecho("static const char* ipNovoHost", "static uint8_t& nivelDe("),
          trecho("#define DNS_PULAR", "\n\n") + "\n",
          trecho("static uint8_t dnsNoLog", "// ----"),
          func("static int statusHttp("), func("static int lerLinha("),
          func("static bool lerRespostaWs("),
          trecho("static void falhaServidorWs();", "// 0.7.2: verificação de atualização pelo GitHub"),
          func("static void __attribute__((noinline)) registrarVoltaLonga("),
          func("static void registrarRodizio() {"),
          trecho("static uint32_t rssiMinT", "\n") + "\n", func("static void notarSinal(")]
open(os.path.join(aqui, "_queda.h"), "w", encoding="utf-8", newline="\n").write("\n".join(partes))
print("_queda.h gerado")
