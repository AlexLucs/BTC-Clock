#!/usr/bin/env python3
"""Extrai ServidorLimitado::podar() do BTC_Clock.ino para _podar.h (usado por teste_podar.cpp).
Uso: py extrair_podar.py; g++ -std=c++17 teste_podar.cpp -o teste_podar; ./teste_podar"""
import os
aqui=os.path.dirname(os.path.abspath(__file__))
s=open(os.path.join(aqui,'..','BTC_Clock.ino'),encoding='utf-8').read()
a=s.index('  uint8_t podar(uint8_t max) {'); b=s.index('    return n;\n  }\n',a)+len('    return n;\n  }\n')
open(os.path.join(aqui,'_podar.h'),'w',encoding='utf-8').write(s[a:b])
