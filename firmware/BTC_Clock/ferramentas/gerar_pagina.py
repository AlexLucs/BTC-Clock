#!/usr/bin/env python3
"""Gera ../pagina.h (PAGINA_GZ e PAGINA_OTA_GZ, gzip) a partir de pagina.html e pagina_ota.html.
Uso: py gerar_pagina.py   (rodar de novo sempre que editar uma das páginas)

0.7.6: compactação melhor, quando as ferramentas existem (o pagina.h gerado vai no repositório,
então só quem gera precisa delas):
  - minificação do HTML, CSS e JS pelo html-minifier-terser (Node: npx baixa sozinho);
  - gzip pelo zopfli (pip install zopfli), compatível com qualquer navegador.
Sem elas, minificação leve (espaços no início das linhas) e gzip -9, como até a 0.7.5.
--leve força o caminho antigo.
0.7.9: a pagina.html sai em duas variantes no mesmo pagina.h, sob #if PRODUCAO: a de produção sem os trechos
entre <!--diag--> e <!--/diag--> (HTML) e entre /*diag*/ e /*fim*/ (JS); a de desenvolvimento só sem as marcas."""
import gzip, os, re, shutil, subprocess, sys, tempfile

aqui = os.path.dirname(os.path.abspath(__file__))
saida = os.path.join(aqui, "..", "pagina.h")
leve = "--leve" in sys.argv


def variante(html, producao):
    """0.7.9: tira o diagnóstico (produção) ou só as marcas (desenvolvimento)."""
    if producao:
        html = re.sub(r"<!--diag-->.*?<!--/diag-->", "", html, flags=re.S)
        html = re.sub(r"/\*diag\*/.*?/\*fim\*/", "", html, flags=re.S)
    else:
        html = html.replace("<!--diag-->", "").replace("<!--/diag-->", "").replace("/*diag*/", "").replace("/*fim*/", "")
    if re.search(r"diag-->|/\*diag\*/|/\*fim\*/", html):
        raise SystemExit("marca de diagnóstico sem par")
    return html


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
VARIANTES = (("pagina.html", "PAGINA_GZ", False), ("pagina.html", "PAGINA_GZ", True), ("pagina_ota.html", "PAGINA_OTA_GZ", None))
for arquivo, nome, producao in VARIANTES:
    origem = os.path.join(aqui, arquivo)
    texto = open(origem, encoding="utf-8").read()
    if producao is not None:
        texto = variante(texto, producao)
    with tempfile.TemporaryDirectory() as t:
        caminho = os.path.join(t, arquivo)
        with open(caminho, "w", encoding="utf-8", newline="\n") as f:
            f.write(texto)
        html = minificar(caminho)
    modo = "minificado"
    if html is None:
        # minificação leve e segura: tira espaços no início das linhas e linhas vazias
        html = "\n".join(l.strip() for l in texto.splitlines() if l.strip())
        modo = "leve"
    dados, como = comprimir(html.encode("utf-8"))
    linhas = [", ".join(f"0x{b:02x}" for b in dados[i:i + 16]) for i in range(0, len(dados), 16)]
    rot = arquivo + ("" if producao is None else " (produção)" if producao else " (desenvolvimento)")
    abre = "" if producao is None else "#if PRODUCAO\n" if producao else "#if !PRODUCAO\n"
    fecha = "#endif\n" if producao is not None else ""
    partes.append(f"{abre}// {rot}: {len(html.encode())} B de HTML ({modo}) -> {len(dados)} B ({como})\n"
                  f"static const uint8_t {nome}[] PROGMEM = {{\n  " + ",\n  ".join(linhas) + f"\n}};\n{fecha}")
    print(f"{rot}: {len(html.encode())} B ({modo}) -> {len(dados)} B ({como})")
with open(saida, "w", encoding="utf-8", newline="\n") as f:
    f.write("\n".join(partes))
