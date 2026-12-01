#!/usr/bin/env python3
"""Gera ../pagina.h (PAGINA_GZ e PAGINA_OTA_GZ, gzip) a partir de pagina.html e pagina_ota.html.
Só biblioteca padrão. Uso: py gerar_pagina.py   (rodar de novo sempre que editar uma das páginas)"""
import gzip, os

aqui = os.path.dirname(os.path.abspath(__file__))
saida = os.path.join(aqui, "..", "pagina.h")
partes = ["// Gerado por ferramentas/gerar_pagina.py a partir de ferramentas/pagina*.html. Não editar.\n#pragma once\n"]
for arquivo, nome in (("pagina.html", "PAGINA_GZ"), ("pagina_ota.html", "PAGINA_OTA_GZ")):
    html = open(os.path.join(aqui, arquivo), encoding="utf-8").read()
    # minificação leve e segura: tira espaços no início das linhas e linhas vazias
    html = "\n".join(l.strip() for l in html.splitlines() if l.strip())
    dados = gzip.compress(html.encode("utf-8"), compresslevel=9, mtime=0)
    linhas = [", ".join(f"0x{b:02x}" for b in dados[i:i + 16]) for i in range(0, len(dados), 16)]
    partes.append(f"// {arquivo}: {len(html.encode())} B de HTML -> {len(dados)} B em gzip\n"
                  f"static const uint8_t {nome}[] PROGMEM = {{\n  " + ",\n  ".join(linhas) + "\n};\n")
    print(f"{arquivo}: {len(html.encode())} B -> {len(dados)} B (gzip)")
with open(saida, "w", encoding="utf-8", newline="\n") as f:
    f.write("\n".join(partes))
