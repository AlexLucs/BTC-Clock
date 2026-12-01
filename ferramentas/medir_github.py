#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
medir_github.py - mede, no PC e na mesma rede do relógio, tudo o que o
BTC Clock precisa saber para se atualizar sozinho pelo GitHub.

Só biblioteca padrão. Grava medicao_github_AAAAMMDD_HHMMSS.txt e .json.

Seções:
  1. API do GitHub: release, lista de arquivos, User-Agent, limites
  2. Redirecionamentos (github.com -> servidor de arquivos): cada salto,
     tamanho do Location e dos cabeçalhos, validade do link assinado
  3. Download do arquivo grande (como o .bin): registros TLS, velocidade
  4. Range (retomar download) e keep-alive (vários pedaços numa conexão)
  4b. Download em pedaços (1.1): o .bin inteiro em pedaços de 2/3/4 KB por
     Range numa conexão mantida, como o relógio faria; registros por resposta
  4c. Link expirado (1.1, opcional com --expiracao, ~5 min de espera)
  5. DNS: Quad9 (consulta própria, como o relógio), roteador e sistema
  6. TLS "cru": o ClientHello do relógio (só ECDHE-RSA-AES128-GCM-SHA256,
     X25519/P-256), MFLN, record_size_limit, ECDSA, tipo de certificado
  7. Conclusões: nível de buffer, memória estimada, o que falta no firmware

Uso:
  py medir_github.py                       (padrão: esp8266/Arduino 3.1.2)
  py medir_github.py --repo DONO/REPO --tag v0.8.0
  py medir_github.py --rodadas 5 --kb 600 --max-ips 4
  py medir_github.py --expiracao          (inclui o teste do link vencido)
"""

import argparse
import base64
import datetime
import json
import os
import random
import socket
import ssl
import statistics
import struct
import sys
import time
import urllib.parse

VERSAO = "1.1.0"
UA = "BTC-Clock/0.7.1 (ESP8266)"

# Relógio: buffer TLS de recepção = nível + 325 B; registro de N bytes cabe
# se N + 5 <= nível + 325 (ver context.md, "TLS").
NIVEIS = [4096, 6144, 8192, 16384]
BEARSSL_RX_EXTRA = 325
UPDATER_BUF = 4096        # buffer de setor do Updater (heap, durante a gravação)
VALIDADOR = 1128          # validador X.509 mínimo (heap, durante o handshake)

CIFRAS = {0xC02F: "ECDHE-RSA-AES128-GCM-SHA256", 0xC030: "ECDHE-RSA-AES256-GCM-SHA384",
          0xC02B: "ECDHE-ECDSA-AES128-GCM-SHA256", 0xC02C: "ECDHE-ECDSA-AES256-GCM-SHA384",
          0xCCA8: "ECDHE-RSA-CHACHA20", 0xCCA9: "ECDHE-ECDSA-CHACHA20"}
CURVAS = {0x001D: "X25519", 0x0017: "P-256", 0x0018: "P-384", 0x0019: "P-521"}
ALERTAS = {10: "unexpected_message", 20: "bad_record_mac", 22: "record_overflow",
           40: "handshake_failure", 42: "bad_certificate", 47: "illegal_parameter",
           50: "decode_error", 70: "protocol_version", 71: "insufficient_security",
           80: "internal_error", 110: "unsupported_extension", 112: "unrecognized_name"}

HOSTS_BASE = ["github.com", "api.github.com", "objects.githubusercontent.com",
              "release-assets.githubusercontent.com", "raw.githubusercontent.com",
              "codeload.github.com"]

# Endereços forçados (host=ip) e porta: usados só para teste local.
FORCAR = {}
PORTA = 443


# --------------------------------------------------------------- relatório
class Relatorio:
    def __init__(self):
        self.linhas = []
        self.dados = {"versao_script": VERSAO, "inicio": datetime.datetime.now().isoformat()}

    def l(self, txt=""):
        print(txt, flush=True)
        self.linhas.append(txt)

    def secao(self, titulo):
        self.l("")
        self.l("=" * 78)
        self.l(titulo)
        self.l("=" * 78)


R = Relatorio()


def ms(seg):
    return "%.0f ms" % (seg * 1000) if seg < 10 else "%.1f s" % seg


def b(n):
    return "{:,} B".format(n).replace(",", ".")


# --------------------------------------------------------------- DNS próprio
def _dns_nome(buf, off, prof=0):
    partes = []
    pulou = False
    fim = off
    while True:
        if prof > 20 or off >= len(buf):
            raise ValueError("nome DNS inválido")
        n = buf[off]
        if n & 0xC0 == 0xC0:
            p = ((n & 0x3F) << 8) | buf[off + 1]
            if not pulou:
                fim = off + 2
            pulou = True
            off = p
            prof += 1
            continue
        if n == 0:
            if not pulou:
                fim = off + 1
            break
        partes.append(buf[off + 1:off + 1 + n].decode("ascii", "replace"))
        off += 1 + n
    return ".".join(partes), fim


def dns_consulta(nome, servidor, prazo=1.5):
    """Consulta tipo A por UDP, como o dns_simples.cpp. Devolve (ips, cnames, s)."""
    ident = random.randrange(65536)
    q = struct.pack(">HHHHHH", ident, 0x0100, 1, 0, 0, 0)
    for parte in nome.split("."):
        q += bytes([len(parte)]) + parte.encode()
    q += b"\x00" + struct.pack(">HH", 1, 1)
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.settimeout(prazo / 2)
    t0 = time.perf_counter()
    try:
        resp = None
        for _ in range(2):                     # repete na metade do prazo
            s.sendto(q, (servidor, 53))
            try:
                while True:
                    d, _a = s.recvfrom(1500)
                    if len(d) >= 12 and struct.unpack(">H", d[:2])[0] == ident:
                        resp = d
                        break
                break
            except socket.timeout:
                continue
        if resp is None:
            raise TimeoutError("sem resposta em %.1f s" % prazo)
    finally:
        s.close()
    dt = time.perf_counter() - t0
    _id, flags, qd, an, _ns, _ar = struct.unpack(">HHHHHH", resp[:12])
    if flags & 0x000F:
        raise ValueError("rcode %d" % (flags & 0xF))
    off = 12
    for _ in range(qd):
        _n, off = _dns_nome(resp, off)
        off += 4
    ips, cnames = [], []
    for _ in range(an):
        _n, off = _dns_nome(resp, off)
        tipo, _cl, _ttl, rl = struct.unpack(">HHIH", resp[off:off + 10])
        off += 10
        if tipo == 1 and rl == 4:
            ips.append(socket.inet_ntoa(resp[off:off + 4]))
        elif tipo == 5:
            cnames.append(_dns_nome(resp, off)[0])
        off += rl
    return ips, cnames, dt


def resolver_sistema(host):
    if host in FORCAR:
        return [FORCAR[host]]
    r = []
    for ai in socket.getaddrinfo(host, PORTA, socket.AF_INET, socket.SOCK_STREAM):
        ip = ai[4][0]
        if ip not in r:
            r.append(ip)
    return r


# --------------------------------------------------------------- registros TLS
class Registros:
    """Separa o fluxo bruto recebido em registros TLS (só para medir)."""

    def __init__(self):
        self.cru = b""
        self.hs = []      # tamanhos de registros que não são dados (22, 20, 21)
        self.dados = []   # tamanhos de registros de dados (23)

    def alimentar(self, d):
        self.cru += d
        while len(self.cru) >= 5:
            tipo = self.cru[0]
            n = struct.unpack(">H", self.cru[3:5])[0]
            if len(self.cru) < 5 + n:
                break
            (self.dados if tipo == 23 else self.hs).append(n)
            self.cru = self.cru[5 + n:]


def nivel_para(n):
    for lv in NIVEIS:
        if n + 5 <= lv + BEARSSL_RX_EXTRA:
            return lv
    return None


def resumo_regs(lst):
    if not lst:
        return "nenhum"
    s = sorted(lst)
    acima = sum(1 for x in lst if x + 5 > NIVEIS[0] + BEARSSL_RX_EXTRA)
    return "%d registros, P50 %s, máx %s, acima do nível de 4 KB: %d" % (
        len(lst), b(int(statistics.median(s))), b(s[-1]), acima)


# --------------------------------------------------------------- conexão medida
class TLSMedido:
    """TLS 1.2 com a cifra do relógio, via MemoryBIO, contando os registros."""

    def __init__(self, host, ip, timeout, cifras="ECDHE-RSA-AES128-GCM-SHA256"):
        ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_CLIENT)
        ctx.check_hostname = False
        ctx.verify_mode = ssl.CERT_NONE           # como o relógio
        ctx.minimum_version = ssl.TLSVersion.TLSv1_2
        ctx.maximum_version = ssl.TLSVersion.TLSv1_2
        ctx.set_ciphers(cifras)
        self.host, self.ip = host, ip
        self.regs = Registros()
        self.rx = 0
        self.tx = 0
        t0 = time.perf_counter()
        self.sock = socket.create_connection((ip, PORTA), timeout)
        self.t_tcp = time.perf_counter() - t0
        self.inc, self.out = ssl.MemoryBIO(), ssl.MemoryBIO()
        self.obj = ctx.wrap_bio(self.inc, self.out, server_hostname=host)
        t1 = time.perf_counter()
        while True:
            try:
                self.obj.do_handshake()
                break
            except ssl.SSLWantReadError:
                self._enviar()
                self._receber()
        self._enviar()
        self.t_tls = time.perf_counter() - t1
        self.cifra = self.obj.cipher()
        self.pend = b""
        self.fim = False

    def _enviar(self):
        d = self.out.read()
        if d:
            self.tx += len(d)
            self.sock.sendall(d)

    def _receber(self):
        d = self.sock.recv(65536)
        if not d:
            raise EOFError("servidor fechou")
        self.rx += len(d)
        self.regs.alimentar(d)
        self.inc.write(d)

    def escrever(self, dados):
        self.obj.write(dados)
        self._enviar()

    def _mais(self):
        if self.fim:
            return False
        while True:
            try:
                d = self.obj.read(65536)
                if not d:
                    self.fim = True
                    return False
                self.pend += d
                return True
            except ssl.SSLWantReadError:
                self._enviar()
                try:
                    self._receber()
                except EOFError:
                    self.fim = True
                    return False
            except (ssl.SSLZeroReturnError, ssl.SSLEOFError):
                self.fim = True
                return False

    def ler_cabecalho(self):
        while b"\r\n\r\n" not in self.pend:
            if not self._mais():
                raise EOFError("conexão fechada antes do fim do cabeçalho")
        i = self.pend.index(b"\r\n\r\n") + 4
        cab, self.pend = self.pend[:i], self.pend[i:]
        return cab

    def ler_ate(self, n):
        while len(self.pend) < n and self._mais():
            pass
        d, self.pend = self.pend[:n], self.pend[n:]
        return d

    def ler_tudo(self, limite):
        while len(self.pend) < limite and self._mais():
            pass
        d, self.pend = self.pend[:limite], self.pend[limite:]
        return d

    def fechar(self):
        try:
            self.sock.close()
        except OSError:
            pass


def montar_pedido(host, caminho, extra=None, ua=True, manter=False, metodo="GET"):
    linhas = ["%s %s HTTP/1.1" % (metodo, caminho), "Host: %s" % host]
    if ua:
        linhas.append("User-Agent: %s" % UA)
    linhas.append("Accept: */*")
    for k, v in (extra or {}).items():
        linhas.append("%s: %s" % (k, v))
    linhas.append("Connection: %s" % ("keep-alive" if manter else "close"))
    return ("\r\n".join(linhas) + "\r\n\r\n").encode()


def ler_resposta(c, max_corpo, t_envio, exato=False):
    cab = c.ler_cabecalho()
    t_cab = time.perf_counter()
    txt = cab.decode("latin-1")
    linhas = txt.split("\r\n")
    status = int(linhas[0].split()[1])
    cabecalhos = []
    for ln in linhas[1:]:
        if ":" in ln:
            k, v = ln.split(":", 1)
            cabecalhos.append((k.strip().lower(), v.strip()))
    h = dict(cabecalhos)
    clen = int(h["content-length"]) if "content-length" in h else None
    chunked = "chunked" in h.get("transfer-encoding", "").lower()
    if clen is not None:
        corpo = c.ler_ate(min(clen, max_corpo)) if exato or clen <= max_corpo else c.ler_tudo(max_corpo)
    else:
        corpo = c.ler_tudo(max_corpo)
    t_fim = time.perf_counter()
    if chunked:
        corpo = desfazer_chunked(corpo)
    return {"status": status, "linha": linhas[0], "cab_bytes": len(cab), "cab": cabecalhos,
            "h": h, "clen": clen, "chunked": chunked, "corpo": corpo,
            "t_primeiro_byte": t_cab - t_envio, "t_corpo": t_fim - t_cab}


def desfazer_chunked(d):
    out = b""
    while d:
        i = d.find(b"\r\n")
        if i < 0:
            break
        try:
            n = int(d[:i].split(b";")[0], 16)
        except ValueError:
            break
        if n == 0:
            break
        out += d[i + 2:i + 2 + n]
        d = d[i + 4 + n:]
    return out


def http(url, max_corpo=1 << 20, extra=None, ua=True, timeout=15, ip=None):
    u = urllib.parse.urlsplit(url)
    host = u.hostname
    caminho = u.path + ("?" + u.query if u.query else "")
    if ip is None:
        ip = resolver_sistema(host)[0]
    c = TLSMedido(host, ip, timeout)
    try:
        t = time.perf_counter()
        c.escrever(montar_pedido(host, caminho, extra, ua))
        r = ler_resposta(c, max_corpo, t)
    finally:
        c.fechar()
    r.update({"host": host, "ip": ip, "url": url, "t_tcp": c.t_tcp, "t_tls": c.t_tls,
              "cifra": c.cifra[0] if c.cifra else None, "regs_hs": c.regs.hs,
              "regs_dados": c.regs.dados, "rx": c.rx, "tx": c.tx})
    return r


def seguir(url, extra=None, max_corpo=4096, saltos=6, timeout=15):
    lista = []
    for _ in range(saltos):
        r = http(url, max_corpo=max_corpo, extra=extra, timeout=timeout)
        lista.append(r)
        if r["status"] in (301, 302, 303, 307, 308) and "location" in r["h"]:
            url = urllib.parse.urljoin(url, r["h"]["location"])
            continue
        break
    return lista


# --------------------------------------------------------------- link assinado
def validade_link(loc):
    """Tenta achar quando o link assinado do servidor de arquivos expira."""
    q = urllib.parse.parse_qs(urllib.parse.urlsplit(loc).query)
    agora = time.time()
    achados = []
    for k in ("jwt", "token"):
        if k in q:
            try:
                meio = q[k][0].split(".")[1]
                meio += "=" * (-len(meio) % 4)
                p = json.loads(base64.urlsafe_b64decode(meio))
                for c in ("exp", "nbf", "iat"):
                    if c in p:
                        achados.append("%s.%s = %+d s" % (k, c, int(p[c] - agora)))
            except Exception as e:  # noqa
                achados.append("%s ilegível (%s)" % (k, e))
    if "X-Amz-Expires" in q and "X-Amz-Date" in q:
        try:
            t = datetime.datetime.strptime(q["X-Amz-Date"][0], "%Y%m%dT%H%M%SZ").replace(
                tzinfo=datetime.timezone.utc).timestamp()
            achados.append("X-Amz expira em %+d s" % int(t + int(q["X-Amz-Expires"][0]) - agora))
        except Exception:
            pass
    if "se" in q:
        try:
            t = datetime.datetime.fromisoformat(q["se"][0].replace("Z", "+00:00")).timestamp()
            achados.append("se (Azure) expira em %+d s" % int(t - agora))
        except Exception:
            achados.append("se = %s" % q["se"][0])
    if "Expires" in q:
        try:
            achados.append("Expires em %+d s" % int(int(q["Expires"][0]) - agora))
        except ValueError:
            pass
    return achados, sorted(q.keys())


# --------------------------------------------------------------- ClientHello cru
def client_hello(host, cifras, mfln=None, rsl=None, grupos=(0x001D, 0x0017)):
    def ext(tipo, dados):
        return struct.pack(">HH", tipo, len(dados)) + dados

    nome = host.encode()
    exts = ext(0, struct.pack(">HBH", len(nome) + 3, 0, len(nome)) + nome)
    g = b"".join(struct.pack(">H", x) for x in grupos)
    exts += ext(10, struct.pack(">H", len(g)) + g)
    exts += ext(11, b"\x01\x00")
    sa = b"".join(struct.pack(">H", x) for x in (0x0401, 0x0501, 0x0601, 0x0403, 0x0503, 0x0201))
    exts += ext(13, struct.pack(">H", len(sa)) + sa)
    exts += ext(0xFF01, b"\x00")
    if mfln:
        exts += ext(1, bytes([mfln]))
    if rsl:
        exts += ext(28, struct.pack(">H", rsl))
    cs = b"".join(struct.pack(">H", x) for x in cifras)
    corpo = (b"\x03\x03" + os.urandom(32) + b"\x00" + struct.pack(">H", len(cs)) + cs +
             b"\x01\x00" + struct.pack(">H", len(exts)) + exts)
    hs = b"\x01" + len(corpo).to_bytes(3, "big") + corpo
    return b"\x16\x03\x01" + struct.pack(">H", len(hs)) + hs


def der_tlv(buf, off):
    tag = buf[off]
    n = buf[off + 1]
    off += 2
    if n & 0x80:
        k = n & 0x7F
        n = int.from_bytes(buf[off:off + k], "big")
        off += k
    return tag, off, off + n


def chave_do_certificado(der):
    rsa = bytes.fromhex("06092a864886f70d010101")
    ec = bytes.fromhex("06072a8648ce3d0201")
    i = der.find(rsa)
    if i >= 0:
        try:
            _t, _a, fim = der_tlv(der, i)          # OID
            if der[fim] == 0x05:                    # NULL
                _t, _a, fim = der_tlv(der, fim)
            t, a, _f = der_tlv(der, fim)            # BIT STRING
            if t == 0x03:
                _t, a2, _f2 = der_tlv(der, a + 1)   # SEQUENCE RSAPublicKey
                _t, ia, ifim = der_tlv(der, a2)     # INTEGER n
                n = der[ia:ifim].lstrip(b"\x00")
                return "RSA-%d" % (len(n) * 8 - (8 - n[0].bit_length()))
        except Exception:
            pass
        return "RSA"
    if der.find(ec) >= 0:
        if der.find(bytes.fromhex("06082a8648ce3d030107")) >= 0:
            return "ECDSA P-256"
        if der.find(bytes.fromhex("06052b81040022")) >= 0:
            return "ECDSA P-384"
        return "ECDSA"
    return "desconhecida"


def nomes_cn(der):
    out = []
    oid = bytes.fromhex("0603550403")
    i = der.find(oid)
    while i >= 0 and len(out) < 2:
        try:
            _t, a, f = der_tlv(der, i + 5)
            out.append(der[a:f].decode("utf-8", "replace"))
        except Exception:
            break
        i = der.find(oid, i + 5)
    return out  # [emissor, titular] na ordem do certificado


def hello_cru(host, ip, cifras, mfln=None, rsl=None, timeout=10):
    r = {"cifras_oferecidas": [CIFRAS.get(c, hex(c)) for c in cifras], "mfln": mfln, "rsl": rsl}
    t0 = time.perf_counter()
    try:
        s = socket.create_connection((ip, PORTA), timeout)
    except OSError as e:
        r["erro"] = "TCP: %s" % e
        return r
    regs = []
    buf = b""
    hs = b""
    try:
        s.sendall(client_hello(host, cifras, mfln, rsl))
        fim = False
        while not fim:
            while len(buf) >= 5 and not fim:
                tipo = buf[0]
                n = struct.unpack(">H", buf[3:5])[0]
                if len(buf) < 5 + n:
                    break
                carga, buf = buf[5:5 + n], buf[5 + n:]
                regs.append(n)
                if tipo == 21:
                    r["alerta"] = ALERTAS.get(carga[1], str(carga[1])) if len(carga) > 1 else "?"
                    fim = True
                elif tipo == 22:
                    hs += carga
                    while len(hs) >= 4:
                        mt = hs[0]
                        ml = int.from_bytes(hs[1:4], "big")
                        if len(hs) < 4 + ml:
                            break
                        corpo, hs = hs[4:4 + ml], hs[4 + ml:]
                        if mt == 2:
                            p = 35 + corpo[34]
                            c = struct.unpack(">H", corpo[p:p + 2])[0]
                            r["cifra"] = CIFRAS.get(c, hex(c))
                            p += 3
                            ex = {}
                            if p + 2 <= len(corpo):
                                el = struct.unpack(">H", corpo[p:p + 2])[0]
                                p += 2
                                lim = p + el
                                while p + 4 <= lim:
                                    et, eln = struct.unpack(">HH", corpo[p:p + 4])
                                    ex[et] = corpo[p + 4:p + 4 + eln]
                                    p += 4 + eln
                            r["ext_servidor"] = sorted(ex.keys())
                            r["mfln_eco"] = (1 in ex)
                            r["rsl_eco"] = struct.unpack(">H", ex[28])[0] if 28 in ex and len(ex[28]) == 2 else None
                        elif mt == 11:
                            p = 3
                            certs = []
                            while p + 3 <= len(corpo):
                                cl = int.from_bytes(corpo[p:p + 3], "big")
                                certs.append(corpo[p + 3:p + 3 + cl])
                                p += 3 + cl
                            r["n_certs"] = len(certs)
                            r["cadeia_bytes"] = ml
                            if certs:
                                r["chave"] = chave_do_certificado(certs[0])
                                r["cn"] = nomes_cn(certs[0])
                        elif mt == 12:
                            if corpo and corpo[0] == 3:
                                cv = struct.unpack(">H", corpo[1:3])[0]
                                r["curva"] = CURVAS.get(cv, hex(cv))
                        elif mt == 14:
                            fim = True
                            break
            if fim:
                break
            d = s.recv(65536)
            if not d:
                r["fechou"] = True
                break
            buf += d
    except socket.timeout:
        r["erro"] = "prazo"
    except OSError as e:
        r["erro"] = str(e)
    finally:
        s.close()
    r["ms"] = (time.perf_counter() - t0) * 1000
    r["registros"] = regs
    r["maior_registro"] = max(regs) if regs else 0
    r["aceito"] = "cifra" in r and "alerta" not in r and "erro" not in r
    return r


# =============================================================== seções
def secao_api(args, timeout):
    R.secao("1. API do GitHub (release, arquivos, User-Agent, limites)")
    caminho = "/repos/%s/releases/%s" % (args.repo, "tags/" + args.tag if args.tag else "latest")
    url = "https://api.github.com" + caminho
    res = {"url": url}
    assets = []
    try:
        r = http(url, max_corpo=4 << 20, timeout=timeout)
        res["com_ua"] = {k: r[k] for k in ("status", "cab_bytes", "clen", "chunked",
                                           "t_tcp", "t_tls", "t_primeiro_byte")}
        res["com_ua"]["corpo"] = len(r["corpo"])
        res["com_ua"]["regs_dados_max"] = max(r["regs_dados"] or [0])
        R.l("GET %s" % url)
        R.l("  %s · cabeçalho %s · corpo %s%s · TCP %s, TLS %s, 1º byte %s" % (
            r["linha"], b(r["cab_bytes"]), b(len(r["corpo"])), " (chunked)" if r["chunked"] else "",
            ms(r["t_tcp"]), ms(r["t_tls"]), ms(r["t_primeiro_byte"])))
        R.l("  registros: %s" % resumo_regs(r["regs_dados"]))
        for k in ("x-ratelimit-limit", "x-ratelimit-remaining", "x-ratelimit-reset", "etag",
                  "cache-control", "content-encoding"):
            if k in r["h"]:
                v = r["h"][k]
                if k == "x-ratelimit-reset":
                    v += " (em %d s)" % (int(v) - int(time.time()))
                R.l("  %s: %s" % (k, v))
                res[k] = v
        if r["status"] == 200:
            j = json.loads(r["corpo"])
            res["tag"] = j.get("tag_name")
            R.l("  release %s, publicada %s, %d arquivo(s)" % (j.get("tag_name"), j.get("published_at"),
                                                            len(j.get("assets", []))))
            for a in j.get("assets", []):
                assets.append({"nome": a["name"], "tam": a["size"], "url": a["browser_download_url"]})
                R.l("    %-45s %s" % (a["name"][:45], b(a["size"])))
            # ETag: um pedido condicional (304) não conta no limite
            if "etag" in r["h"]:
                r2 = http(url, max_corpo=4096, extra={"If-None-Match": r["h"]["etag"]}, timeout=timeout)
                R.l("  If-None-Match: %s (restante do limite: %s)" % (
                    r2["linha"], r2["h"].get("x-ratelimit-remaining")))
                res["if_none_match"] = r2["status"]
    except Exception as e:
        R.l("  ERRO: %s" % e)
        res["erro"] = str(e)
    try:
        r = http(url, max_corpo=4096, ua=False, timeout=timeout)
        R.l("Sem User-Agent: %s" % r["linha"])
        res["sem_ua"] = r["status"]
    except Exception as e:
        R.l("Sem User-Agent: ERRO %s" % e)
        res["sem_ua"] = str(e)
    R.dados["api"] = res
    return assets


def escolher(assets, kb):
    if not assets:
        return None, None
    pequeno = min(assets, key=lambda a: a["tam"])
    grandes = [a for a in assets if a["tam"] >= kb * 1024]
    grande = min(grandes, key=lambda a: a["tam"]) if grandes else max(assets, key=lambda a: a["tam"])
    return pequeno, grande


def mostrar_saltos(saltos, rotulo):
    R.l("%s:" % rotulo)
    out = []
    for i, r in enumerate(saltos):
        loc = r["h"].get("location", "")
        R.l("  salto %d: %s (%s) %s · cabeçalho %s%s · TCP %s, TLS %s (%s), 1º byte %s" % (
            i + 1, r["host"], r["ip"], r["linha"].split(" ", 1)[1], b(r["cab_bytes"]),
            (" · Location %s" % b(len(loc))) if loc else "", ms(r["t_tcp"]), ms(r["t_tls"]),
            r["cifra"], ms(r["t_primeiro_byte"])))
        R.l("          registros de handshake: máx %s · de dados: %s" % (
            b(max(r["regs_hs"] or [0])), resumo_regs(r["regs_dados"])))
        info = {"host": r["host"], "ip": r["ip"], "status": r["status"], "cab_bytes": r["cab_bytes"],
                "location_len": len(loc), "regs_hs_max": max(r["regs_hs"] or [0]),
                "regs_dados": r["regs_dados"], "t_tls": r["t_tls"], "cifra": r["cifra"]}
        if loc:
            val, chaves = validade_link(loc)
            R.l("          Location -> %s" % urllib.parse.urlsplit(loc).hostname)
            R.l("          parâmetros: %s" % ", ".join(chaves))
            for v in val:
                R.l("          validade: %s" % v)
            info["validade"] = val
            info["parametros"] = chaves
        h = r["h"]
        for k in ("content-length", "accept-ranges", "content-type", "etag", "last-modified",
                  "cache-control", "x-cache", "via", "age"):
            if k in h:
                R.l("          %s: %s" % (k, h[k][:100]))
        info["h"] = {k: h[k] for k in ("content-length", "accept-ranges", "etag") if k in h}
        out.append(info)
    return out


def secao_redirecionamentos(args, pequeno, timeout):
    R.secao("2. Redirecionamentos (arquivo pequeno, como o manifest.json)")
    res = {}
    urls = []
    if pequeno:
        urls.append(("arquivo pequeno (%s, %s)" % (pequeno["nome"], b(pequeno["tam"])), pequeno["url"]))
    urls.append(("releases/latest", "https://github.com/%s/releases/latest" % args.repo))
    if args.manifesto:
        urls.append(("--manifesto", args.manifesto))
    for rot, url in urls:
        try:
            s = seguir(url, max_corpo=64 * 1024, timeout=timeout)
            res[rot] = mostrar_saltos(s, "%s: %s" % (rot, url))
            if pequeno and rot.startswith("arquivo pequeno") and s[-1]["status"] == 200:
                ok = len(s[-1]["corpo"]) == pequeno["tam"]
                R.l("  corpo recebido %s (%s)" % (b(len(s[-1]["corpo"])), "confere" if ok else "NÃO confere"))
        except Exception as e:
            R.l("%s: ERRO %s" % (rot, e))
            res[rot] = {"erro": str(e)}
    R.dados["redirecionamentos"] = res


def secao_download(args, grande, timeout):
    R.secao("3. Download do arquivo grande (como o .bin), %d rodada(s), até %d KB" % (args.rodadas, args.kb))
    res = []
    if not grande:
        R.l("Nenhum arquivo na release.")
        return res
    R.l("Arquivo: %s (%s)" % (grande["nome"], b(grande["tam"])))
    for rd in range(args.rodadas):
        try:
            s = seguir(grande["url"], max_corpo=args.kb * 1024, timeout=timeout)
            info = mostrar_saltos(s, "Rodada %d" % (rd + 1))
            f = s[-1]
            taxa = len(f["corpo"]) / f["t_corpo"] / 1024 if f["t_corpo"] > 0 else 0
            R.l("  baixado %s em %s (%.0f KB/s no PC) · rx bruto %s" % (
                b(len(f["corpo"])), ms(f["t_corpo"]), taxa, b(f["rx"])))
            hist = {}
            for n in f["regs_dados"]:
                faixa = nivel_para(n) or "maior que 16 KB"
                hist[faixa] = hist.get(faixa, 0) + 1
            R.l("  registros de dados por nível de buffer necessário: %s" % ", ".join(
                "%s: %d" % (k, v) for k, v in sorted(hist.items(), key=lambda x: str(x[0]))))
            res.append({"saltos": info, "baixado": len(f["corpo"]), "kb_s": taxa})
        except Exception as e:
            R.l("Rodada %d: ERRO %s" % (rd + 1, e))
            res.append({"erro": str(e)})
        time.sleep(1)
    R.dados["download"] = res
    return res


def secao_range(grande, timeout):
    R.secao("4. Range (retomar o download) e keep-alive (vários pedaços numa conexão)")
    res = {}
    if not grande:
        return
    meio = grande["tam"] // 2
    try:
        # Range desde o github.com, reenviado em cada salto (como o relógio faria)
        s = seguir(grande["url"], extra={"Range": "bytes=%d-%d" % (meio, meio + 4095)}, timeout=timeout)
        f = s[-1]
        R.l("Range bytes=%d-%d pelo caminho todo: %s · Content-Range: %s · corpo %s" % (
            meio, meio + 4095, f["linha"], f["h"].get("content-range", "-"), b(len(f["corpo"]))))
        res["range"] = {"status": f["status"], "content_range": f["h"].get("content-range"),
                        "corpo": len(f["corpo"])}
        # Keep-alive: 3 pedaços de 4 KB na mesma conexão do servidor de arquivos
        final = None
        if len(s) >= 2:
            final = s[-2]["h"].get("location")
        if final:
            u = urllib.parse.urlsplit(urllib.parse.urljoin(grande["url"], final))
            ip = resolver_sistema(u.hostname)[0]
            c = TLSMedido(u.hostname, ip, timeout)
            caminho = u.path + ("?" + u.query if u.query else "")
            oks = []
            try:
                for k in range(3):
                    ini = k * 65536
                    t = time.perf_counter()
                    c.escrever(montar_pedido(u.hostname, caminho, {"Range": "bytes=%d-%d" % (ini, ini + 4095)},
                                             manter=True))
                    r = ler_resposta(c, 4096, t, exato=True)
                    oks.append("%d (%s, %s)" % (r["status"], b(len(r["corpo"])), ms(r["t_primeiro_byte"])))
                    if r["h"].get("connection", "").lower() == "close":
                        oks.append("servidor pediu close")
                        break
            except Exception as e:
                oks.append("ERRO %s" % e)
            finally:
                c.fechar()
            R.l("Keep-alive, 3 pedidos na mesma conexão (%s): %s" % (u.hostname, " · ".join(oks)))
            res["keepalive"] = oks
            # O mesmo link assinado, de novo, em conexão nova (reuso do Location)
            r = http(urllib.parse.urlunsplit(u), max_corpo=1024, extra={"Range": "bytes=0-1023"}, timeout=timeout)
            R.l("Mesmo link assinado em conexão nova: %s" % r["linha"])
            res["reuso_link"] = r["status"]
    except Exception as e:
        R.l("ERRO: %s" % e)
        res["erro"] = str(e)
    R.dados["range"] = res


def secao_pedacos(grande, args, timeout):
    R.secao("4b. Download em pedaços por Range numa conexão mantida (simula o relógio)")
    res = {}
    if not grande:
        return res
    total = min(args.kb * 1024, grande["tam"])
    try:
        s = seguir(grande["url"], max_corpo=1024, extra={"Range": "bytes=0-1023"}, timeout=timeout)
        loc = s[-2]["h"].get("location") if len(s) >= 2 else None
    except Exception as e:
        R.l("ERRO no redirecionamento: %s" % e)
        return res
    if not loc:
        R.l("Sem redirecionamento; nada a medir.")
        return res
    u = urllib.parse.urlsplit(urllib.parse.urljoin(grande["url"], loc))
    caminho = u.path + ("?" + u.query if u.query else "")
    R.l("Servidor: %s · %s por tamanho de pedaço · limite do buffer de 4 KB: registro <= %s" % (
        u.hostname, b(total), b(NIVEIS[0] + BEARSSL_RX_EXTRA - 5)))
    for tam in [int(x) * 1024 for x in args.pedacos.split(",")]:
        conn = None
        conexoes, erros, fechou_srv = 0, 0, 0
        maiores, cabs, tempos = [], [], []
        acima, outros_status = 0, {}
        ini_total = time.perf_counter()
        off = 0
        tent = 0
        while off < total:
            fim = min(off + tam, total) - 1
            try:
                if conn is None:
                    ip = resolver_sistema(u.hostname)[0]
                    conn = TLSMedido(u.hostname, ip, timeout)
                    conexoes += 1
                antes = len(conn.regs.dados)
                t = time.perf_counter()
                conn.escrever(montar_pedido(u.hostname, caminho, {"Range": "bytes=%d-%d" % (off, fim)},
                                            manter=True))
                r = ler_resposta(conn, fim - off + 1, t, exato=True)
                tempos.append(time.perf_counter() - t)
                novos = conn.regs.dados[antes:]
                m = max(novos) if novos else 0
                maiores.append(m)
                cabs.append(r["cab_bytes"])
                if m + 5 > NIVEIS[0] + BEARSSL_RX_EXTRA:
                    acima += 1
                if r["status"] != 206 or len(r["corpo"]) != fim - off + 1:
                    outros_status[r["status"]] = outros_status.get(r["status"], 0) + 1
                    raise IOError("status %d, corpo %d" % (r["status"], len(r["corpo"])))
                if r["h"].get("connection", "").lower() == "close":
                    fechou_srv += 1
                    conn.fechar()
                    conn = None
                off = fim + 1
                tent = 0
            except Exception as e:
                erros += 1
                tent += 1
                if conn:
                    conn.fechar()
                conn = None
                if tent >= 3:
                    R.l("  %s: desistindo em %s (%s)" % (b(tam), b(off), e))
                    break
        if conn:
            conn.fechar()
        dur = time.perf_counter() - ini_total
        if not maiores:
            continue
        st = sorted(tempos)
        R.l("Pedaços de %s: %d pedidos em %s (%.0f KB/s) · %d conexão(ões) (servidor fechou %d) · erros %d%s" % (
            b(tam), len(maiores), ms(dur), off / dur / 1024 if dur else 0, conexoes, fechou_srv, erros,
            (" · status " + str(outros_status)) if outros_status else ""))
        R.l("  maior registro por resposta: P50 %s · máx %s · respostas acima do nível de 4 KB: %d de %d" % (
            b(int(statistics.median(maiores))), b(max(maiores)), acima, len(maiores)))
        R.l("  cabeçalho da resposta: %s a %s · tempo por pedido: P50 %s, P99 %s, máx %s" % (
            b(min(cabs)), b(max(cabs)), ms(statistics.median(st)), ms(st[int(len(st) * 0.99) - 1 if len(st) > 1 else 0]),
            ms(st[-1])))
        res[tam] = {"pedidos": len(maiores), "conexoes": conexoes, "fechou_srv": fechou_srv, "erros": erros,
                    "maior_max": max(maiores), "maior_p50": statistics.median(maiores), "acima_4k": acima,
                    "cab_min": min(cabs), "cab_max": max(cabs), "dur": dur,
                    "t_p50": statistics.median(st), "t_max": st[-1], "status": outros_status}
        time.sleep(1)
    R.dados["pedacos"] = res
    return res


def secao_latest(args, timeout):
    R.secao("4d. releases/latest/download (o caminho do manifesto)")
    url = "https://github.com/%s/releases/latest/download/%s" % (args.repo, args.latest_arquivo)
    try:
        s = seguir(url, max_corpo=4096, timeout=timeout)
        R.dados["latest_download"] = mostrar_saltos(s, url)
    except Exception as e:
        R.l("ERRO: %s" % e)


def secao_expiracao(pequeno, timeout):
    R.secao("4c. Link assinado vencido")
    if not pequeno:
        return
    s = seguir(pequeno["url"], max_corpo=1024, extra={"Range": "bytes=0-1023"}, timeout=timeout)
    loc = s[-2]["h"].get("location") if len(s) >= 2 else None
    if not loc:
        R.l("Sem redirecionamento.")
        return
    loc = urllib.parse.urljoin(pequeno["url"], loc)
    q = urllib.parse.parse_qs(urllib.parse.urlsplit(loc).query)
    espera = 330
    try:
        meio = q["jwt"][0].split(".")[1]
        meio += "=" * (-len(meio) % 4)
        espera = max(10, int(json.loads(base64.urlsafe_b64decode(meio))["exp"] - time.time()) + 15)
    except Exception:
        pass
    R.l("Esperando %d s até o jwt vencer (Ctrl+C pula)..." % espera)
    try:
        time.sleep(espera)
    except KeyboardInterrupt:
        R.l("pulado")
        return
    r = http(loc, max_corpo=2048, extra={"Range": "bytes=0-1023"}, timeout=timeout)
    R.l("Mesmo link depois de vencer: %s · cabeçalho %s · corpo %s" % (r["linha"], b(r["cab_bytes"]),
                                                                      r["corpo"][:200]))
    R.dados["expiracao"] = {"status": r["status"], "corpo": r["corpo"][:300].decode("latin-1")}


def secao_dns(hosts, args):
    R.secao("5. DNS (consulta própria como o relógio: Quad9 e roteador; e o do sistema)")
    ips = {}
    res = {}
    for h in hosts:
        res[h] = {}
        conj = []
        for nome, srv in (("Quad9", args.dns), ("roteador", args.roteador)):
            tempos, falhas, vistos, cn = [], 0, [], []
            for _ in range(3):
                try:
                    i, c, dt = dns_consulta(h, srv)
                    tempos.append(dt)
                    vistos = i or vistos
                    cn = c or cn
                except Exception as e:
                    falhas += 1
                    last = str(e)
            R.l("%-38s %-8s %s%s · IPs %s%s" % (
                h, nome, " / ".join(ms(t) for t in tempos) or "-",
                (" · %d falha(s) (%s)" % (falhas, last)) if falhas else "",
                ", ".join(vistos) or "-", (" · CNAME " + " > ".join(cn)) if cn else ""))
            res[h][nome] = {"ms": [t * 1000 for t in tempos], "falhas": falhas, "ips": vistos, "cname": cn}
            for x in vistos:
                if x not in conj:
                    conj.append(x)
        try:
            si = resolver_sistema(h)
            R.l("%-38s %-8s %s" % (h, "sistema", ", ".join(si)))
            res[h]["sistema"] = si
            for x in si:
                if x not in conj:
                    conj.append(x)
        except Exception as e:
            R.l("%-38s %-8s ERRO %s" % (h, "sistema", e))
        if h in FORCAR:
            conj = [FORCAR[h]]
        ips[h] = conj[:args.max_ips]
    R.dados["dns"] = res
    return ips


def secao_tls(ips, timeout):
    R.secao("6. TLS cru: o ClientHello do relógio e variações")
    R.l("Relógio: TLS 1.2, só ECDHE-RSA-AES128-GCM-SHA256, X25519/P-256, certificado RSA.")
    casos = [("relógio", [0xC02F], None, None),
             ("relógio + MFLN 4096", [0xC02F], 4, None),
             ("relógio + MFLN 1024", [0xC02F], 2, None),
             ("relógio + record_size_limit 4097", [0xC02F], None, 4097),
             ("só ECDSA-AES128-GCM", [0xC02B], None, None),
             ("ECDSA e RSA (servidor escolhe)", [0xC02B, 0xC02F], None, None)]
    res = {}
    for h, lst in ips.items():
        res[h] = {}
        for ip in lst:
            res[h][ip] = {}
            R.l("")
            R.l("%s (%s)" % (h, ip))
            for rot, cif, mf, rsl in casos:
                r = hello_cru(h, ip, cif, mf, rsl, timeout)
                res[h][ip][rot] = r
                if r["aceito"]:
                    extra = ""
                    if mf:
                        extra += " · MFLN %s" % ("ACEITO" if r.get("mfln_eco") else "ignorado")
                    if rsl:
                        extra += " · record_size_limit %s" % (
                            "aceito (%s)" % r["rsl_eco"] if r.get("rsl_eco") else "ignorado")
                    R.l("  %-34s ok: %s, %s, chave %s, %d cert. (%s) · maior registro %s · %.0f ms%s" % (
                        rot, r["cifra"], r.get("curva", "?"), r.get("chave", "?"), r.get("n_certs", 0),
                        b(r.get("cadeia_bytes", 0)), b(r["maior_registro"]), r["ms"], extra))
                    if rot == "relógio" and r.get("cn"):
                        R.l("  %-34s emissor %s · titular %s" % ("", r["cn"][0], r["cn"][-1]))
                else:
                    R.l("  %-34s RECUSADO: %s" % (rot, r.get("alerta") or r.get("erro") or
                                                  ("fechou" if r.get("fechou") else "?")))
    R.dados["tls"] = res
    return res


def conclusoes(tls, download, args):
    R.secao("7. Conclusões para o firmware")
    # cifra do relógio aceita?
    for h, porip in tls.items():
        ok = [ip for ip, c in porip.items() if c["relógio"]["aceito"]]
        nao = [ip for ip, c in porip.items() if not c["relógio"]["aceito"]]
        chaves = sorted({c["relógio"].get("chave", "?") for c in porip.values() if c["relógio"]["aceito"]})
        mfln = sorted({str(c["relógio + MFLN 4096"].get("mfln_eco")) for c in porip.values()
                       if c["relógio + MFLN 4096"]["aceito"]})
        R.l("%-38s cifra do relógio: %s · chave %s · MFLN aceito: %s" % (
            h, "aceita em todos" if not nao else ("RECUSADA em %s" % ", ".join(nao) if not ok else
                                                  "aceita só em %s" % ", ".join(ok)),
            "/".join(chaves) or "-", "/".join(mfln) or "-"))
    # registros e memória
    maior_dados, maior_hs, maior_loc, maior_cab = 0, 0, 0, 0
    hosts_caminho = set()
    for rd in download:
        for s in rd.get("saltos", []):
            hosts_caminho.add(s["host"])
            maior_dados = max([maior_dados] + s["regs_dados"])
            maior_hs = max(maior_hs, s["regs_hs_max"])
            maior_loc = max(maior_loc, s["location_len"])
            maior_cab = max(maior_cab, s["cab_bytes"])
    if hosts_caminho:
        R.l("")
        R.l("Caminho do download: %s" % " -> ".join(sorted(hosts_caminho)))
        R.l("Maior registro de handshake: %s (nível %s)" % (b(maior_hs), nivel_para(maior_hs)))
        lv = nivel_para(maior_dados)
        R.l("Maior registro de dados:     %s (nível necessário: %s)" % (
            b(maior_dados), "%d (+%d B)" % (lv, BEARSSL_RX_EXTRA) if lv else "acima de 16 KB"))
        R.l("Maior cabeçalho HTTP: %s · maior Location: %s (o relógio precisa guardar o Location para seguir)"
            % (b(maior_cab), b(maior_loc)))
        if lv:
            heap = (0 if lv == NIVEIS[0] else lv + BEARSSL_RX_EXTRA) + UPDATER_BUF + VALIDADOR
            R.l("Heap extra estimado na instalação: %s (buffer de recepção %s + Updater %s + validador %s)" % (
                b(heap), "fixo (4 KB)" if lv == NIVEIS[0] else b(lv + BEARSSL_RX_EXTRA), b(UPDATER_BUF),
                b(VALIDADOR)))
            if lv > NIVEIS[0]:
                R.l("  -> com o WebSocket e a página ativos não cabe (heap livre típico ~15-17 KB);"
                    " modo atualização (reinício só com Wi-Fi, DNS e TLS) é necessário,")
                R.l("     ou MFLN, se algum servidor do caminho aceitar (ver acima).")
    ped = R.dados.get("pedacos") or {}
    if ped:
        R.l("")
        R.l("Download em pedaços (buffer fixo de 4 KB, sem os 16 KB):")
        bons = [t for t, v in sorted(ped.items()) if v["acima_4k"] == 0 and v["erros"] == 0]
        for t, v in sorted(ped.items()):
            R.l("  %s: maior registro %s, %s em %d pedidos -> %s" % (
                b(t), b(v["maior_max"]), ms(v["dur"]), v["pedidos"],
                "CABE" if v["acima_4k"] == 0 else "NÃO cabe em %d resposta(s)" % v["acima_4k"]))
        if bons:
            R.l("  -> maior pedaço que coube sempre: %s (margem %s)" % (
                b(bons[-1]), b(NIVEIS[0] + BEARSSL_RX_EXTRA - 5 - ped[bons[-1]]["maior_max"])))
    R.l("")
    R.l("Medido de: %s · %s" % (socket.gethostname(), datetime.datetime.now().strftime("%d/%m/%Y %H:%M:%S")))


def main():
    global PORTA
    try:
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    except Exception:
        pass
    ap = argparse.ArgumentParser(description="Mede o GitHub para a atualização do BTC Clock.")
    ap.add_argument("--repo", default="esp8266/Arduino", help="DONO/REPO (padrão esp8266/Arduino)")
    ap.add_argument("--tag", default="3.1.2", help="tag da release ('' = latest)")
    ap.add_argument("--manifesto", help="URL extra a seguir (ex.: .../releases/latest/download/manifest.json)")
    ap.add_argument("--kb", type=int, default=600, help="KB a baixar do arquivo grande (padrão 600)")
    ap.add_argument("--rodadas", type=int, default=3, help="rodadas do download (padrão 3)")
    ap.add_argument("--max-ips", type=int, default=3, help="IPs por host no teste de TLS (padrão 3)")
    ap.add_argument("--dns", default="9.9.9.9")
    ap.add_argument("--roteador", default="192.168.101.1")
    ap.add_argument("--hosts", default="", help="hosts extras para DNS/TLS, separados por vírgula")
    ap.add_argument("--timeout", type=float, default=15)
    ap.add_argument("--pedacos", default="2,3,4", help="tamanhos dos pedaços em KB (padrão 2,3,4)")
    ap.add_argument("--latest-arquivo", default="package_esp8266com_index.json",
                    help="arquivo para testar releases/latest/download/<arquivo>")
    ap.add_argument("--expiracao", action="store_true", help="testa o link vencido (~5 min de espera)")
    ap.add_argument("--sem-tls-cru", action="store_true", help="pula a seção 6")
    ap.add_argument("--forcar", action="append", default=[], help=argparse.SUPPRESS)  # host=ip (teste)
    ap.add_argument("--porta", type=int, default=443, help=argparse.SUPPRESS)
    args = ap.parse_args()
    for f in args.forcar:
        h, ip = f.split("=", 1)
        FORCAR[h] = ip
    PORTA = args.porta

    nome = "medicao_github_%s" % datetime.datetime.now().strftime("%Y%m%d_%H%M%S")
    R.l("medir_github.py %s · repo %s · tag %s" % (VERSAO, args.repo, args.tag or "latest"))
    R.dados["args"] = vars(args)
    t0 = time.time()
    try:
        assets = secao_api(args, args.timeout)
        pequeno, grande = escolher(assets, args.kb)
        secao_redirecionamentos(args, pequeno, args.timeout)
        download = secao_download(args, grande, args.timeout) or []
        secao_range(grande, args.timeout)
        secao_pedacos(grande, args, args.timeout)
        secao_latest(args, args.timeout)
        if args.expiracao:
            secao_expiracao(pequeno, args.timeout)
        hosts = list(HOSTS_BASE)
        for rd in download:
            for s in rd.get("saltos", []):
                if s["host"] not in hosts:
                    hosts.append(s["host"])
        for h in filter(None, args.hosts.split(",")):
            if h.strip() not in hosts:
                hosts.append(h.strip())
        ips = secao_dns(hosts, args)
        tls = {} if args.sem_tls_cru else secao_tls(ips, args.timeout)
        conclusoes(tls, download, args)
    except KeyboardInterrupt:
        R.l("\nInterrompido.")
    R.l("Duração: %.0f s" % (time.time() - t0))
    pasta = os.path.dirname(os.path.abspath(__file__))
    with open(os.path.join(pasta, nome + ".txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(R.linhas) + "\n")
    with open(os.path.join(pasta, nome + ".json"), "w", encoding="utf-8") as f:
        json.dump(R.dados, f, ensure_ascii=False, indent=1, default=str)
    R.l("Gravado: %s.txt e .json" % nome)


if __name__ == "__main__":
    main()
