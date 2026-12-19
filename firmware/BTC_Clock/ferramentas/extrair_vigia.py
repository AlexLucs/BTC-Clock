"""0.8.6: extrai do BTC_Clock.ino a vigia dos 30 min para _vigia.h (teste_vigia.cpp)."""
import os
d = os.path.dirname(os.path.abspath(__file__))
s = open(os.path.join(d, "..", "BTC_Clock.ino"), encoding="utf-8").read()
i = s.index("#define VIGIA_MS")
open(os.path.join(d, "_vigia.h"), "w", encoding="utf-8").write("// gerado por extrair_vigia.py\n" + s[i:s.index("\n}\n", i) + 3])
print("_vigia.h gerado")
