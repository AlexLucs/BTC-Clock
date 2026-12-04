"""0.7.7: extrai do BTC_Clock.ino a leitura das telas da configuração (telasDaConfig, inclusive a conversão
da 0.7.6) e a montagem da tabela de pares das rotas (novaTabela). Gera _telas.h para o teste_telas.cpp.
Uso: py extrair_telas.py ; g++ -std=c++17 -I.. teste_telas.cpp -o teste_telas ; ./teste_telas"""
import os

AQUI = os.path.dirname(os.path.abspath(__file__))
s = open(os.path.join(AQUI, "..", "BTC_Clock.ino"), encoding="utf-8").read()

def funcao(assinatura):
    i = s.index(assinatura)
    return s[i:s.index("\n}\n", i) + 3]

partes = [s[s.index("struct Periodo {"):s.index("\n", s.index("static inline Periodo PER(")) + 1],
          "#define PERIODO_PADRAO 2\n",
          funcao("static void telasDaConfig("), funcao("static bool novaTabela(")]
with open(os.path.join(AQUI, "_telas.h"), "w", encoding="utf-8") as f:
    f.write("// Gerado por extrair_telas.py a partir do BTC_Clock.ino\n" + "\n".join(partes))
print("_telas.h gerado")
