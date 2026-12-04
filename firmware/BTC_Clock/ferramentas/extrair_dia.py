"""Extrai do BTC_Clock.ino o que o teste_dia.cpp testa (0.6.5): tabela de períodos, abertura do dia,
vela em curso pelo preço, virada do dia e a opção da variação no dia (gera _dia.h).

Uso: py extrair_dia.py ; g++ -std=c++17 -I.. teste_dia.cpp -o teste_dia ; ./teste_dia"""
import os

AQUI = os.path.dirname(os.path.abspath(__file__))
s = open(os.path.join(AQUI, "..", "BTC_Clock.ino"), encoding="utf-8").read()

def funcao(assinatura):
    i = s.index(assinatura)
    return s[i:s.index("\n}\n", i) + 3]

partes = [s[s.index("struct Periodo {"):s.index("\n", s.index("static inline Periodo PER(")) + 1],
          # 0.7.6/0.7.7: pares da Binance (tabela, Principal, cotação e abertura por par) e a sonda ajustável
          s[s.index("// 0.7.6: pares da Binance numa"):s.index("static void marcarHistorico()")],
          s[s.index("// 0.7.7: intervalo da sonda"):s.index("static void definirAbertura(")]]
for f in ("static void definirAbertura(", "static void velasPorPreco(", "static void novaCotacao(",
          "static bool aberturaPelasVelas(", "static int8_t aberturaPendente(", "static bool aberturasPelasVelas(",
          "static void pedirAbertura(", "static void conferirDia() {", "static void escolherVarDia("):
    partes.append(funcao(f))
with open(os.path.join(AQUI, "_dia.h"), "w", encoding="utf-8") as f:
    f.write("// Gerado por extrair_dia.py a partir do BTC_Clock.ino\n" + "\n".join(partes))
print("_dia.h gerado")
