"""Gera fontes.h (fontes do firmware BTC Clock) a partir da Inter usada pelo btc_tela.py.

Uso:  py gerar_fontes.py [--fontes PASTA] [--saida ../fontes.h]

Cada "face" é um peso da Inter num tamanho fixo, só com os caracteres usados.
Os glifos são desenhados pelo próprio Pillow (o mesmo rasterizador do btc_tela.py),
guardados com 4 bits de transparência, lidos em ordem de linha por toda a área
do glifo, numa sequência de meios bytes (nibbles; o mais alto de cada byte primeiro).
0.7.6: cada nibble é um alfa. Alfa 0 ou 15 vem seguido do comprimento da sequência
menos 1, em grupos de 3 bits (do menos significativo; bit 3 = vem mais um grupo);
qualquer outro alfa vale um pixel. Cada glifo começa num byte inteiro. (Até a 0.7.5:
byte = (alfa << 4) | n, ~25% maior.)

O btc_tela.py escolhe o tamanho exato que cabe na área. No relógio não cabem
dezenas de tamanhos, então há uma escala de tamanhos por elemento e o firmware
escolhe o maior que cabe (mesma regra de encaixe do btc_tela.py).
"""
import argparse
import os
from PIL import Image, ImageDraw, ImageFont, features

# Dígitos tabulares da Inter (todos com a mesma largura): um dígito que muda não desloca
# o resto do número (com os dígitos proporcionais, o preço andava até 10 px). Exige o
# Pillow com libraqm (features.check("raqm")).
TNUM = ["tnum"]

AQUI = os.path.dirname(os.path.abspath(__file__))

DIGITOS = "0123456789"
LETRAS = "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
PREFIXOS = "R$US€"          # 0.7.6: R$, US$ e € (pares.h)

# (nome, peso, tamanho, caracteres)  — tamanhos vêm das medições do btc_tela.py
FACES = [
    # cabeçalho: par ("BTC/BRL", 0.7.6: qualquer par) SemiBold 15; inicial do logo ExtraBold 14
    ("SB15", "SemiBold", 15, LETRAS + DIGITOS + "/"),
    ("XB14", "ExtraBold", 14, LETRAS + DIGITOS),
    # rótulo do painel: "VARIAÇÃO 24H", avisos de atraso e de espera, SemiBold 11
    ("SB11", "SemiBold", 11, "ABCDEFGHIJKLMNOPQRSTUVWXYZÁÃÇÍÓ" + DIGITOS + " ·:/."),
    # 0.6.6: período da tela Gráfico ("6 H · 15 MIN", "1 SEMANA · 8 H"), SemiBold 16 (era o SB11)
    # 0.7.6: com o par antes ("XRP/BRL · 1 DIA · 1 H")
    ("RT16", "SemiBold", 16, LETRAS + DIGITOS + " ·/"),
    # tela Gráfico: preço atual (Bold 20) e variação do período (ExtraBold 17) no topo
    ("HB20", "Bold", 20, PREFIXOS + " " + DIGITOS + ".,"),
    ("HX17", "ExtraBold", 17, "+-%," + DIGITOS),
    # rodapé "dd/mm/aaaa · hh:mm:ss": o btc_tela.py usa 17 ou 18
    ("SB18", "SemiBold", 18, DIGITOS + "/ ·:-"),
    ("SB17", "SemiBold", 17, DIGITOS + "/ ·:-"),
    # telas de partida e de Wi-Fi: "B" grande do logo e texto livre (nome da rede, instruções)
    ("XB96", "ExtraBold", 96, "B"),
    ("TX15", "SemiBold", 15, "".join(chr(c) for c in range(0x20, 0x7F)) + "àáâãçéêíóôõú·"),
    # 0.7.1: senha grande na tela de acesso, só com os símbolos da senha aleatória (sem os confundíveis
    # 0/O, 1/l/i) e o hífen; uma senha escolhida com outros caracteres usa a TX15
    ("PS28", "SemiBold", 28, "abcdefghjkmnpqrstuvwxyz23456789-"),
]
TEXTO_LIVRE = {"TX15", "PS28"}   # texto corrido: sem tnum (hífen e pontuação com a largura normal)

# Tamanho fixo por quantidade de dígitos (decisão do Leon, 23/11/2026): para cada
# quantidade, o maior tamanho em que cabe o número mais largo possível (todos os dígitos
# trocados pelo dígito mais largo da face), com as regras de encaixe do btc_tela.py
# (draw_preco: 232 x 52 px; draw_variacao: 224 x 89 px, espaços de 0,03 do tamanho).
# A mesma conta é refeita no firmware (tela.cpp, modeloEstavel), que acha a face certa.
MODELOS_PRECO = ["88.888", "888.888", "8.888.888"]          # 5, 6 e 7 dígitos
MODELOS_VAR = ["8,88", "88,88", "888,88"]                    # 1, 2 e 3 antes da vírgula


def _largura(fonte, txt):        # soma dos avanços, sem kerning (igual ao firmware)
    return sum(fonte.getlength(c, features=TNUM) for c in txt)


def _modelo(fonte, txt):
    largo = max("0123456789", key=lambda c: fonte.getlength(c, features=TNUM))
    return "".join(largo if c.isdigit() else c for c in txt)


def _altura(fonte, txt):
    topo, base = 10**6, -10**6
    for c in txt:
        _, t, _, b = fonte.getbbox(c, anchor="ls", features=TNUM)
        topo, base = min(topo, t), max(base, b)
    return base - topo


def tamanho_preco(caminho, modelo):
    for t in range(80, 9, -1):
        f = ImageFont.truetype(caminho, t)
        fr = ImageFont.truetype(caminho, max(8, round(t * 0.40)))
        m = _modelo(f, modelo)
        if _largura(fr, "R$") + _largura(f, m) <= 232 and _altura(f, m) <= 52:
            return t
    raise SystemExit("preço não cabe")


def tamanho_var(caminho, modelo):
    for t in range(120, 9, -1):
        f = ImageFont.truetype(caminho, t)
        fs = ImageFont.truetype(caminho, max(8, round(t * 0.45)))
        m = _modelo(f, modelo)
        sinal = max("+-", key=lambda c: fs.getlength(c, features=TNUM))
        if _largura(fs, sinal) + _largura(f, m) + _largura(fs, "%") + 0.06 * t <= 224 and _altura(f, m) <= 89:
            return t
    raise SystemExit("variação não cabe")


def acrescentar_faces(pastas):
    global TAMANHOS_PRECO, TAMANHOS_VAR
    bold, xbold = achar_fonte(pastas, "Bold"), achar_fonte(pastas, "ExtraBold")
    TAMANHOS_PRECO = sorted({tamanho_preco(bold, m) for m in MODELOS_PRECO}, reverse=True)
    TAMANHOS_VAR = sorted({tamanho_var(xbold, m) for m in MODELOS_VAR}, reverse=True)
    # 0.7.8: só o maior tamanho de cada lista é gravado; os outros são faces derivadas dele (a tela
    # reduz a tinta por média de área ao desenhar), com o tamanho nominal guardado para os espaços.
    for t in TAMANHOS_PRECO:
        m = TAMANHOS_PRECO[0]
        FACES.append((f"PR{t}", "Bold", t, DIGITOS + ".,", None if t == m else ("PR%d" % m, t, m)))
        FACES.append((f"PRs{t}", "Bold", max(8, round(t * 0.40)), PREFIXOS, None if t == m else ("PRs%d" % m, t, m)))
    for t in TAMANHOS_VAR:
        m = TAMANHOS_VAR[0]
        FACES.append((f"VA{t}", "ExtraBold", t, DIGITOS + ",", None if t == m else ("VA%d" % m, t, m)))
        FACES.append((f"VAs{t}", "ExtraBold", max(8, round(t * 0.45)), "+-%", None if t == m else ("VAs%d" % m, t, m)))
    print(f"tamanhos: preço {TAMANHOS_PRECO} (5, 6, 7 dígitos); variação {TAMANHOS_VAR} (1, 2, 3 dígitos)")


def achar_fonte(pastas, peso):
    for p in pastas:
        for ext in ("otf", "ttf"):
            c = os.path.join(p, f"Inter-{peso}.{ext}")
            if os.path.isfile(c):
                return c
    raise SystemExit(f"Inter-{peso}.otf não encontrada em: {', '.join(pastas)}")


def rle(alfas):
    nib = []
    i = 0
    while i < len(alfas):
        a = alfas[i]
        n = 1
        if a in (0, 15):
            while i + n < len(alfas) and alfas[i + n] == a:
                n += 1
            nib.append(a)
            m = n - 1
            while True:
                if m < 8:
                    nib.append(m)
                    break
                nib.append(8 | (m & 7))
                m >>= 3
        else:
            nib.append(a)
        i += n
    if len(nib) % 2:
        nib.append(0)
    return bytes((nib[k] << 4) | nib[k + 1] for k in range(0, len(nib), 2))


def glifo(fonte, ch, feats=TNUM):
    l, t, r, b = fonte.getbbox(ch, anchor="ls", features=feats)
    av = fonte.getlength(ch, features=feats)
    w, h = max(0, r - l), max(0, b - t)
    if w == 0 or h == 0:
        return dict(x=0, y=0, w=0, h=0, av=av, dados=b"")
    img = Image.new("L", (w, h), 0)
    ImageDraw.Draw(img).text((-l, -t), ch, font=fonte, fill=255, anchor="ls", features=feats)
    alfas = [(v * 15 + 127) // 255 for v in (img.get_flattened_data() if hasattr(img, "get_flattened_data") else img.getdata())]
    return dict(x=l, y=t, w=w, h=h, av=av, dados=rle(alfas))


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--fontes", default=None, help="pasta com Inter-SemiBold/Bold/ExtraBold.otf")
    ap.add_argument("--saida", default=os.path.join(AQUI, "..", "fontes.h"))
    a = ap.parse_args()
    if not features.check("raqm"):
        raise SystemExit("O Pillow instalado não tem libraqm: sem ela não há dígitos tabulares (tnum).")
    pastas = [a.fontes] if a.fontes else [os.path.join(AQUI, "fonts"), AQUI]
    acrescentar_faces(pastas)

    linhas = ["// Gerado por ferramentas/gerar_fontes.py — não editar à mão.",
              "// Inter (SIL Open Font License), glifos de 4 bits comprimidos.",
              "#pragma once", '#include "fonte_tipos.h"', ""]
    total = 0
    resumo = []
    escalas = []                                     # 0.7.8: (num, den) das faces derivadas; índice 0 = nenhuma
    for f in FACES:
        if len(f) > 4 and f[4] and (f[4][1], f[4][2]) not in escalas:
            escalas.append((f[4][1], f[4][2]))
    linhas.append("static const uint8_t ESCALAS[][2] PROGMEM = {{1, 1}"
                  + "".join(f", {{{a}, {b}}}" for a, b in escalas) + "};")
    linhas.append("")
    ngl = {}
    for face in FACES:
        nome, peso, tam, chars = face[:4]
        der = face[4] if len(face) > 4 else None
        if der:
            o, a_, b_ = der
            linhas.append(f"static const Face F_{nome} = {{G_{o}, D_{o}, {ngl[o]}, {tam}, {escalas.index((a_, b_)) + 1}}};"
                          f"   // {o} × {a_}/{b_}")
            linhas.append("")
            resumo.append(f"{nome:7} {peso:9} {tam:3}px  = {o} × {a_}/{b_}")
            continue
        fonte = ImageFont.truetype(achar_fonte(pastas, peso), tam)
        chars = "".join(sorted(set(chars), key=ord))
        dados = bytearray()
        defs = []
        for ch in chars:
            g = glifo(fonte, ch, [] if nome in TEXTO_LIVRE else TNUM)
            for k in ("x", "y", "w", "h"):
                lim = (-128, 127) if k in "xy" else (0, 255)
                if not lim[0] <= g[k] <= lim[1]:
                    raise SystemExit(f"{nome} '{ch}': {k}={g[k]} fora do limite")
            defs.append(f"  {{{ord(ch)}, {g['x']}, {g['y']}, {g['w']}, {g['h']}, "
                        f"{round(g['av'] * 16)}, {len(dados)}}}")
            dados += g["dados"]
        if len(dados) > 65535:
            raise SystemExit(f"{nome}: dados acima de 64 KB (ofs é de 16 bits)")
        linhas.append(f"static const GlifoDef G_{nome}[] PROGMEM = {{")
        linhas.append(",\n".join(defs))
        linhas.append("};")
        linhas.append(f"static const uint8_t D_{nome}[] PROGMEM = {{")
        for i in range(0, len(dados), 24):
            linhas.append("  " + ",".join(str(x) for x in dados[i:i + 24]) + ",")
        linhas.append("};")
        linhas.append(f"static const Face F_{nome} = {{G_{nome}, D_{nome}, {len(chars)}, {tam}, 0}};")
        ngl[nome] = len(chars)
        linhas.append("")
        tam_bytes = len(dados) + len(chars) * 10
        total += tam_bytes
        resumo.append(f"{nome:7} {peso:9} {tam:3}px {len(chars):3} glifos {tam_bytes:6} B")

    def lista(nome, prefixo, tamanhos):
        itens = ", ".join(f"{{&F_{prefixo}{t}, &F_{prefixo}s{t}}}" for t in tamanhos)
        return [f"static const ParFaces {nome}[] = {{{itens}}};",
                f"static const uint8_t {nome}_N = {len(tamanhos)};"]

    linhas += lista("PRECO", "PR", TAMANHOS_PRECO)
    linhas += lista("VARIACAO", "VA", TAMANHOS_VAR)
    linhas.append("static const Face* const RODAPE[] = {&F_SB18, &F_SB17};")
    linhas.append("static const uint8_t RODAPE_N = 2;")
    linhas.append(f"// total: {total} bytes")
    with open(a.saida, "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(linhas) + "\n")
    print("\n".join(resumo))
    print(f"total {total} B ({total / 1024:.1f} KB) -> {os.path.abspath(a.saida)}")


if __name__ == "__main__":
    main()
