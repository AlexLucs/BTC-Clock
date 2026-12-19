#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
assinar.py - monta e assina o manifest.txt de uma versão do BTC Clock, ou
confere um manifesto já assinado. Só biblioteca padrão.

Formato (UTF-8, uma chave=valor por linha, '\\n', nesta ordem):
  produto=BTC Clock
  versao=0.7.3
  tamanho=497152
  sha256=<64 hex minúsculos>
  arquivo=BTC_Clock_0.7.3.bin
  config=1
  publicado=2026-12-05T18:00:00Z
  notas=<texto curto, sem quebra de linha>
  assinatura=<base64 da assinatura RSA PKCS#1 v1.5 / SHA-256>
A assinatura cobre os bytes exatos de todas as linhas anteriores, inclusive
o '\\n' final da linha 'notas'. A linha 'assinatura' é a última.

Assinar (a chave vem de --chave ARQUIVO ou da variável BTC_CLOCK_CHAVE):
  py assinar.py BTC_Clock_0.7.3.bin --versao 0.7.3 --notas "..." [-o manifest.txt]
Conferir (manifesto e, se dado, o .bin):
  py assinar.py --conferir manifest.txt --publica chave_publica.pem [--bin BTC_Clock_0.7.3.bin]
"""
import argparse
import base64
import datetime
import hashlib
import json
import os
import re
import sys

ORDEM = ["produto", "versao", "tamanho", "sha256", "arquivo", "config", "publicado", "notas"]
PREFIXO_SHA256 = bytes.fromhex("3031300d060960864801650304020105000420")   # DigestInfo
MAX_MANIFESTO = 1024


def ler_chave_privada(caminho):
    texto = open(caminho, encoding="ascii").read() if caminho else os.environ.get("BTC_CLOCK_CHAVE", "")
    if not texto.strip():
        raise SystemExit("Sem chave: use --chave ARQUIVO ou a variável BTC_CLOCK_CHAVE.")
    d = json.loads(base64.b64decode(texto.strip()))
    if d.get("formato") != "btc-clock-rsa-1":
        raise SystemExit("Formato de chave desconhecido.")
    return {c: int(d[c], 16) for c in ("n", "e", "d", "p", "q")}


def ler_chave_publica(caminho):
    txt = open(caminho, encoding="ascii").read()
    der = base64.b64decode("".join(l for l in txt.splitlines() if not l.startswith("-----")))
    # SPKI -> BIT STRING -> SEQUENCE { n, e }
    i = der.index(b"\x03", der.index(bytes.fromhex("2a864886f70d010101")))

    def tlv(b, o):
        n = b[o + 1]
        o2 = o + 2
        if n & 0x80:
            k = n & 0x7F
            n = int.from_bytes(b[o2:o2 + k], "big")
            o2 += k
        return o2, o2 + n

    a, _ = tlv(der, i)
    a, _ = tlv(der, a + 1)
    na, nf = tlv(der, a)
    ea, ef = tlv(der, nf)
    return int.from_bytes(der[na:nf], "big"), int.from_bytes(der[ea:ef], "big")


def _em(dados, k):
    h = hashlib.sha256(dados).digest()
    t = PREFIXO_SHA256 + h
    return b"\x00\x01" + b"\xff" * (k - len(t) - 3) + b"\x00" + t


def assinar_bytes(dados, ch):
    k = (ch["n"].bit_length() + 7) // 8
    m = int.from_bytes(_em(dados, k), "big")
    # CRT
    dp, dq = ch["d"] % (ch["p"] - 1), ch["d"] % (ch["q"] - 1)
    qinv = pow(ch["q"], -1, ch["p"])
    m1, m2 = pow(m, dp, ch["p"]), pow(m, dq, ch["q"])
    s = (m2 + ch["q"] * ((qinv * (m1 - m2)) % ch["p"]))
    if pow(s, ch["e"], ch["n"]) != m:
        raise SystemExit("Falha interna na assinatura.")
    return s.to_bytes(k, "big")


def conferir_bytes(dados, assinatura, n, e):
    k = (n.bit_length() + 7) // 8
    if len(assinatura) != k:
        return False
    return pow(int.from_bytes(assinatura, "big"), e, n).to_bytes(k, "big") == _em(dados, k)


def versao_ok(v):
    return re.fullmatch(r"\d{1,3}\.\d{1,3}\.\d{1,3}", v) is not None


def montar(args, ch):
    binario = open(args.bin, "rb").read()
    if not binario or binario[0] != 0xE9:
        raise SystemExit("O arquivo não é uma imagem do ESP8266 (primeiro byte deve ser 0xE9).")
    if not versao_ok(args.versao):
        raise SystemExit("Versão deve ser x.y.z.")
    # 0.8.0: variante pelo nome na release: "..._dev.bin" = Desenvolvimento ("BTC Clock x.y.z dev" no binário);
    # sem sufixo = Estável ("BTC Clock x.y.z"). O relógio
    # também confere o nome: um manifesto de uma variante nunca aponta para o arquivo da outra.
    dev = (args.arquivo or os.path.basename(args.bin)).endswith("_dev.bin")
    texto_v = "BTC Clock %s%s" % (args.versao, " dev" if dev else "")
    if (texto_v + "\0").encode() not in binario:
        raise SystemExit("O .bin não contém o texto '%s' (versão ou variante errada?)." % texto_v)
    for campo in (args.notas, args.arquivo or ""):
        if "\n" in campo or "\r" in campo:
            raise SystemExit("Notas e nome do arquivo não podem ter quebra de linha.")
    if len(args.notas.encode("utf-8")) > 200:
        raise SystemExit("Notas com mais de 200 bytes: o relógio recusaria o manifesto.")
    valores = {
        "produto": "BTC Clock",
        "versao": args.versao,
        "tamanho": str(len(binario)),
        "sha256": hashlib.sha256(binario).hexdigest(),
        "arquivo": args.arquivo or os.path.basename(args.bin),
        "config": str(args.config),
        "publicado": args.publicado or datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"),
        "notas": args.notas,
    }
    corpo = "".join("%s=%s\n" % (c, valores[c]) for c in ORDEM).encode("utf-8")
    assin = base64.b64encode(assinar_bytes(corpo, ch)).decode()
    texto = corpo + ("assinatura=%s\n" % assin).encode()
    if len(texto) > MAX_MANIFESTO:
        raise SystemExit("Manifesto com %d B (máximo %d): encurte as notas." % (len(texto), MAX_MANIFESTO))
    return texto


def conferir(args):
    texto = open(args.conferir, "rb").read()
    i = texto.rfind(b"assinatura=")
    if i <= 0 or not texto.endswith(b"\n") or len(texto) > MAX_MANIFESTO:
        print("ERRO: manifesto mal formado")
        return 1
    corpo, assin = texto[:i], base64.b64decode(texto[i + 11:].strip())
    linhas = corpo.decode("utf-8").splitlines()
    chaves = [l.split("=", 1)[0] for l in linhas]
    if chaves != ORDEM:
        print("ERRO: campos fora da ordem: %s" % chaves)
        return 1
    n, e = ler_chave_publica(args.publica)
    ok = conferir_bytes(corpo, assin, n, e)
    print("Assinatura: %s" % ("VÁLIDA" if ok else "INVÁLIDA"))
    v = dict(l.split("=", 1) for l in linhas)
    for c in ORDEM:
        print("  %-10s %s" % (c, v[c]))
    if args.bin_conf:
        b = open(args.bin_conf, "rb").read()
        bate = len(b) == int(v["tamanho"]) and hashlib.sha256(b).hexdigest() == v["sha256"]
        print(".bin: %s" % ("confere" if bate else "NÃO confere"))
        ok = ok and bate
    return 0 if ok else 1


def main():
    try:
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    except Exception:
        pass
    ap = argparse.ArgumentParser()
    ap.add_argument("bin", nargs="?")
    ap.add_argument("--versao")
    ap.add_argument("--notas", default="")
    ap.add_argument("--arquivo", help="nome do .bin na release (padrão: o do arquivo)")
    ap.add_argument("--config", type=int, default=1, help="versão do formato da configuração (padrão 1)")
    ap.add_argument("--publicado", help="data UTC (padrão: agora)")
    ap.add_argument("--chave", help="arquivo da chave privada (padrão: variável BTC_CLOCK_CHAVE)")
    ap.add_argument("-o", "--saida", default="manifest.txt")
    ap.add_argument("--conferir", help="manifesto a conferir")
    ap.add_argument("--publica", help="chave_publica.pem (para --conferir)")
    ap.add_argument("--bin", dest="bin_conf", help="o .bin a conferir com o manifesto")
    a = ap.parse_args()
    if a.conferir:
        if not a.publica:
            raise SystemExit("--conferir exige --publica")
        return conferir(a)
    if not a.bin or not a.versao:
        ap.error("informe o .bin e --versao")
    texto = montar(a, ler_chave_privada(a.chave))
    with open(a.saida, "wb") as f:
        f.write(texto)
    print("Gravado %s (%d B)" % (a.saida, len(texto)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
