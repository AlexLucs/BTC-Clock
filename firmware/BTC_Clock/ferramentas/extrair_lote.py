"""Extrai do BTC_Clock.ino o lote do histórico (0.6.6: um passo por volta do loop) para o teste_lote.cpp
(gera _lote.h). Uso: py extrair_lote.py ; g++ -std=c++17 -I.. teste_lote.cpp -o teste_lote ; ./teste_lote"""
import os

AQUI = os.path.dirname(os.path.abspath(__file__))
s = open(os.path.join(AQUI, "..", "BTC_Clock.ino"), encoding="utf-8").read()

def funcao(assinatura):
    i = s.index(assinatura)
    return s[i:s.index("\n}\n", i) + 3]

partes = [s[s.index("struct Periodo {"):s.index("\n", s.index("static inline Periodo PER(")) + 1],
          s[s.index("// 0.7.6: pares da Binance numa"):s.index("static void marcarHistorico()")],   # 0.7.6/0.7.7
          funcao("static uint8_t paresEmUso()"), funcao("static void chavesVelas("),
          funcao("static void definirAbertura("), funcao("static bool buscarGrafico("),
          # 0.7.7: abertura por par e cotação inicial (de aberturaPelasVelas até antes da cópia entre gráficos)
          s[s.index("// 0.6.5: abertura do dia pelas velas já carregadas"):s.index("// Gráficos com a mesma vela da Binance")],
          funcao("static void copiarDasFontes("),
          s[s.index("static bool precisaBusca()"):s.index("\n", s.index("static bool precisaBusca()")) + 1]]
i = s.index("static bool     loteAtivo")
partes.append(s[i:s.index("static void buscarHistorico() {")])
partes.append(funcao("static void buscarHistorico() {"))
with open(os.path.join(AQUI, "_lote.h"), "w", encoding="utf-8") as f:
    f.write("// Gerado por extrair_lote.py a partir do BTC_Clock.ino\n" + "\n".join(partes))
print("_lote.h gerado")
