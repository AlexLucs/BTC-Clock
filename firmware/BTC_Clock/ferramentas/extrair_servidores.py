"""Extrai do BTC_Clock.ino o código da troca/volta de servidores (gera _servidores.h, _cabeca.h e _aguentou.h).
Uso: py extrair_servidores.py   e depois   g++ -std=c++17 teste_servidores.cpp -o teste_servidores   e   ./teste_servidores [millis inicial]"""
import sys
import os
os.chdir(os.path.dirname(os.path.abspath(__file__)))
s = open(sys.argv[1] if len(sys.argv) > 1 else "../BTC_Clock.ino", encoding="utf-8").read()
def trecho(ini, fim_marca):
    a = s.index(ini); b = s.index(fim_marca, a); return s[a:b]
partes = [
    s[s.index("static uint32_t desde("):s.index("\n", s.index("static uint32_t desde("))+1],
    trecho("struct ServidorWs {", "#define LIMITE_ATRASO_S"),
    trecho("static uint8_t  servidorWs = 0;", "static uint8_t  hostHist = 0;"),
    # 0.7.2: até o bloco da verificação de atualização (que fica antes do vigiarWs e não é testado aqui)
    trecho("static void falhaServidorWs();", "// 0.7.2: verificação de atualização pelo GitHub"),
    trecho("static void escolherServidores(", "// Aplica (com conferência de faixa"),
]
open("_servidores.h", "w", encoding="utf-8").write("// gerado por extrair_servidores.py\n" + "\n".join(partes))
# cabeça do vigiarWs (a checagem dos 30 min) e o trecho do "aguentou 60 s"
v = s.index("__attribute__((noinline)) static void vigiarWs()")
cab = s[s.index("\n", v)+1 : s.index("  if (!wsAberto) {", v)]
c60 = trecho("  if (wsTesteVolta >= 0 && millis() - wsDesdeMs >= 60000) {", "  if (wsComVelas")  if "  if (wsComVelas" in s[v:] else None
open("_cabeca.h", "w", encoding="utf-8").write(cab)
a = s.index("  if (wsTesteVolta >= 0 && millis() - wsDesdeMs >= 60000) {")
b = s.index("  }\n", a) + 4
open("_aguentou.h", "w", encoding="utf-8").write(s[a:b])
print("ok")
