#!/usr/bin/env python3
"""Gera ../pagina.h (PAGINA_GZ e PAGINA_OTA_GZ, gzip) a partir de pagina.html e pagina_ota.html.
Uso: py gerar_pagina.py   (rodar de novo sempre que editar uma das páginas)

0.7.6: compactação melhor, quando as ferramentas existem (o pagina.h gerado vai no repositório,
então só quem gera precisa delas):
  - minificação do HTML, CSS e JS pelo html-minifier-terser (Node: npx baixa sozinho);
  - gzip pelo zopfli (pip install zopfli), compatível com qualquer navegador.
Sem elas, minificação leve (espaços no início das linhas) e gzip -9, como até a 0.7.5.
--leve força o caminho antigo."""
import gzip, os, shutil, subprocess, sys, tempfile

aqui = os.path.dirname(os.path.abspath(__file__))
saida = os.path.join(aqui, "..", "pagina.h")
leve = "--leve" in sys.argv


def minificar(caminho):
    """HTML minificado pelo html-minifier-terser, ou None se não houver Node/npx."""
    npx = shutil.which("npx") or shutil.which("npx.cmd")
    if leve or not npx:
        return None
    with tempfile.TemporaryDirectory() as t:
        destino = os.path.join(t, "p.html")
        r = subprocess.run([npx, "--yes", "html-minifier-terser@7.2.0", "--collapse-whitespace", "--remove-comments",
                            "--minify-css", "true", "--minify-js", "true", caminho, "-o", destino],
                           capture_output=True, text=True)
        if r.returncode or not os.path.isfile(destino):
            print("  (html-minifier-terser falhou; minificação leve)\n  " + r.stderr.strip()[:300])
            return None
        return open(destino, encoding="utf-8").read()


def comprimir(dados):
    try:
        import zopfli.gzip
        return zopfli.gzip.compress(dados, numiterations=100), "zopfli"
    except ImportError:
        return gzip.compress(dados, compresslevel=9, mtime=0), "gzip -9"


partes = ["// Gerado por ferramentas/gerar_pagina.py a partir de ferramentas/pagina*.html. Não editar.\n#pragma once\n"]
for arquivo, nome in (("pagina.html", "PAGINA_GZ"), ("pagina_ota.html", "PAGINA_OTA_GZ")):
    caminho = os.path.join(aqui, arquivo)
    html = minificar(caminho)
    modo = "minificado"
    if html is None:
        html = open(caminho, encoding="utf-8").read()
        # minificação leve e segura: tira espaços no início das linhas e linhas vazias
        html = "\n".join(l.strip() for l in html.splitlines() if l.strip())
        modo = "leve"
    dados, como = comprimir(html.encode("utf-8"))
    linhas = [", ".join(f"0x{b:02x}" for b in dados[i:i + 16]) for i in range(0, len(dados), 16)]
    partes.append(f"// {arquivo}: {len(html.encode())} B de HTML ({modo}) -> {len(dados)} B ({como})\n"
                  f"static const uint8_t {nome}[] PROGMEM = {{\n  " + ",\n  ".join(linhas) + "\n};\n")
    print(f"{arquivo}: {len(html.encode())} B ({modo}) -> {len(dados)} B ({como})")
with open(saida, "w", encoding="utf-8", newline="\n") as f:
    f.write("\n".join(partes))
