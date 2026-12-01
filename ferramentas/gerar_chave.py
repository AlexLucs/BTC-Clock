#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
gerar_chave.py - gera, UMA vez, o par de chaves RSA-2048 que assina as
atualizações do BTC Clock. Só biblioteca padrão.

Grava (na pasta indicada, padrão: a do script):
  chave_privada.txt   SEGREDO. Vai inteira para o segredo BTC_CLOCK_CHAVE do
                      GitHub Actions e para um backup privado (pendrive etc.).
                      Nunca no repositório, nunca em conversa.
  chave_publica.h     Vai para o firmware (BTC_Clock/chave_publica.h).
  chave_publica.pem   Pública, para conferir assinaturas com o OpenSSL.

Uso: py gerar_chave.py [--pasta DIR]
Recusa sobrescrever uma chave existente (trocar a chave exige gravar um
firmware com a chave pública nova ANTES de publicar com ela).
"""
import argparse
import base64
import hashlib
import json
import os
import secrets
import sys

E = 65537
BITS = 2048


def _primo_provavel(n, rodadas=64):
    if n < 2:
        return False
    for p in (2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37):
        if n % p == 0:
            return n == p
    d, s = n - 1, 0
    while d % 2 == 0:
        d //= 2
        s += 1
    for _ in range(rodadas):
        a = secrets.randbelow(n - 3) + 2
        x = pow(a, d, n)
        if x in (1, n - 1):
            continue
        for _ in range(s - 1):
            x = pow(x, 2, n)
            if x == n - 1:
                break
        else:
            return False
    return True


def _primo(bits):
    while True:
        c = secrets.randbits(bits) | (1 << (bits - 1)) | (1 << (bits - 2)) | 1
        if c % E != 1 and _primo_provavel(c):
            return c


def gerar():
    while True:
        p, q = _primo(BITS // 2), _primo(BITS // 2)
        if p == q:
            continue
        n = p * q
        if n.bit_length() != BITS:
            continue
        fi = (p - 1) * (q - 1)
        d = pow(E, -1, fi)
        return {"n": n, "e": E, "d": d, "p": p, "q": q}


# --- DER mínimo para o .pem público (SubjectPublicKeyInfo) ---
def _der_len(n):
    if n < 128:
        return bytes([n])
    b = n.to_bytes((n.bit_length() + 7) // 8, "big")
    return bytes([0x80 | len(b)]) + b


def _der(tag, conteudo):
    return bytes([tag]) + _der_len(len(conteudo)) + conteudo


def _der_int(v):
    b = v.to_bytes((v.bit_length() + 8) // 8, "big")
    return _der(0x02, b)


def pem_publica(n, e):
    rsa_pub = _der(0x30, _der_int(n) + _der_int(e))
    alg = _der(0x30, bytes.fromhex("06092a864886f70d010101") + b"\x05\x00")
    spki = _der(0x30, alg + _der(0x03, b"\x00" + rsa_pub))
    b64 = base64.b64encode(spki).decode()
    linhas = [b64[i:i + 64] for i in range(0, len(b64), 64)]
    return "-----BEGIN PUBLIC KEY-----\n" + "\n".join(linhas) + "\n-----END PUBLIC KEY-----\n"


def impressao(n):
    return hashlib.sha256(n.to_bytes(BITS // 8, "big")).hexdigest()[:16]


def cabecalho_c(n, e):
    nb = n.to_bytes(BITS // 8, "big")
    eb = e.to_bytes(3, "big")
    linhas = []
    for i in range(0, len(nb), 16):
        linhas.append("  " + ", ".join("0x%02X" % x for x in nb[i:i + 16]) + ",")
    return (
        "// Gerado por gerar_chave.py. Chave PÚBLICA de assinatura das atualizações.\n"
        "// Impressão (SHA-256 do módulo, 16 primeiros dígitos): %s\n"
        "#pragma once\n#include <stdint.h>\n#ifndef PROGMEM\n#define PROGMEM\n#endif\n\n"
        "static const uint8_t CHAVE_PUB_N[%d] PROGMEM = {\n%s\n};\n"
        "static const uint8_t CHAVE_PUB_E[3] PROGMEM = { %s };\n"
        "#define CHAVE_PUB_ID \"%s\"\n"
    ) % (impressao(n), len(nb), "\n".join(linhas), ", ".join("0x%02X" % x for x in eb), impressao(n))


def main():
    try:
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    except Exception:
        pass
    ap = argparse.ArgumentParser()
    ap.add_argument("--pasta", default=os.path.dirname(os.path.abspath(__file__)))
    a = ap.parse_args()
    priv = os.path.join(a.pasta, "chave_privada.txt")
    if os.path.exists(priv):
        print("Já existe %s. Não sobrescrevo (ver o cabeçalho do script)." % priv)
        return 1
    print("Gerando RSA-%d (pode levar alguns segundos)..." % BITS)
    k = gerar()
    dados = {"formato": "btc-clock-rsa-1", "bits": BITS,
             **{c: format(k[c], "x") for c in ("n", "e", "d", "p", "q")}}
    texto = base64.b64encode(json.dumps(dados).encode()).decode()
    with open(priv, "w", encoding="ascii") as f:
        f.write(texto + "\n")
    with open(os.path.join(a.pasta, "chave_publica.h"), "w", encoding="utf-8") as f:
        f.write(cabecalho_c(k["n"], k["e"]))
    with open(os.path.join(a.pasta, "chave_publica.pem"), "w", encoding="ascii") as f:
        f.write(pem_publica(k["n"], k["e"]))
    print("Impressão da chave: %s" % impressao(k["n"]))
    print("chave_privada.txt  -> segredo BTC_CLOCK_CHAVE no GitHub + backup privado. NUNCA no repositório.")
    print("chave_publica.h    -> firmware")
    print("chave_publica.pem  -> conferência com OpenSSL (pública)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
