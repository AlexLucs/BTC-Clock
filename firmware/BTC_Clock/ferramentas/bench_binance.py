#!/usr/bin/env python3
"""Benchmark dos servidores da Binance e dos DNS, na rede do relógio (rodar no PC, na mesma rede).

Mede o que o relógio faz, com a mesma cifra (TLS 1.2, ECDHE-RSA-AES128-GCM-SHA256) e o mesmo pedido:
  1. DNS: cada servidor DNS resolve cada endereço da Binance (tempo e IP entregue). DNS diferentes
     podem entregar IPs diferentes do mesmo endereço (CDN): isso muda a distância até o servidor.
  2. Histórico (/api/v3/klines, 16 velas, como uma página do relógio): conexão TCP, handshake TLS e
     resposta, numa conexão nova a cada rodada, em cada IP.
  3. Cotação (WebSocket): conexão TCP, handshake TLS e resposta 101.
No fim, a ordem sugerida (do mais rápido ao mais lento) para as listas do firmware, pelo IP que o
DNS principal do relógio entrega.

Só biblioteca padrão. Uso (PowerShell 7, na pasta do script):
    py bench_binance.py                    # 5 rodadas por IP, DNS principal 9.9.9.9
    py bench_binance.py -n 10              # mais rodadas
    py bench_binance.py --dns 1.1.1.1      # outro DNS principal (o do relógio)
    py bench_binance.py --roteador 192.168.0.1
Grava também bench_binance_AAAAMMDD_HHMMSS.txt ao lado do script: mande esse arquivo.
"""
import argparse
import datetime
import os
import random
import socket
import ssl
import statistics
import struct
import sys
import time

# Os mesmos do firmware (BTC_Clock.ino: HOSTS_HIST e SERVIDORES_WS)
HOSTS_HIST = ["api.binance.com", "api-gcp.binance.com", "data-api.binance.vision",
              "api1.binance.com", "api2.binance.com", "api3.binance.com", "api4.binance.com"]
HOSTS_WS = [("data-stream.binance.vision", 443), ("stream.binance.com", 9443), ("stream.binance.com", 443)]
DNS_CONHECIDOS = [("9.9.9.9", "Quad9"), ("149.112.112.112", "Quad9 (2º)"), ("1.1.1.1", "Cloudflare"),
                  ("8.8.8.8", "Google"), ("208.67.222.222", "OpenDNS"), ("94.140.14.140", "AdGuard")]
CIFRA = "ECDHE-RSA-AES128-GCM-SHA256"   # a única do cliente TLS do relógio
CAMINHO_HIST = "/api/v3/klines?symbol=BTCBRL&interval=1h&limit=16"
CAMINHO_WS = "/stream?streams=btcbrl@miniTicker"
PRAZO = 8.0

saida = []


def p(t=""):
    print(t, flush=True)
    saida.append(t)


def ms(x):
    return "-" if x is None else f"{x * 1000:.0f}"


# ---------------------------------------------------------------- DNS (consulta tipo A por UDP)
def montar_consulta(ident, nome):
    q = struct.pack(">HHHHHH", ident, 0x0100, 1, 0, 0, 0)
    for parte in nome.rstrip(".").split("."):
        q += bytes([len(parte)]) + parte.encode("ascii")
    return q + b"\x00" + struct.pack(">HH", 1, 1)


def pular_nome(b, i):
    while True:
        if i >= len(b):
            raise ValueError("cortada")
        n = b[i]
        if n == 0:
            return i + 1
        if n & 0xC0 == 0xC0:
            return i + 2
        i += 1 + n


def ler_resposta(b, ident):
    if len(b) < 12:
        raise ValueError("curta")
    rid, flags, qd, an = struct.unpack(">HHHH", b[:8])
    if rid != ident or not flags & 0x8000:
        raise ValueError("id")
    if flags & 0xF:
        raise ValueError(f"rcode {flags & 0xF}")
    i = 12
    for _ in range(qd):
        i = pular_nome(b, i) + 4
    ips = []
    for _ in range(an):
        i = pular_nome(b, i)
        tipo, _cl, _ttl, n = struct.unpack(">HHIH", b[i:i + 10])
        i += 10
        if tipo == 1 and n == 4:
            ips.append(socket.inet_ntoa(b[i:i + 4]))
        i += n
    return ips


def consultar(servidor, nome, porta=53, prazo=2.0):
    """(segundos, [ips]) ou (None, erro). Uma nova tentativa se a primeira não responder."""
    ident = random.randrange(65536)
    q = montar_consulta(ident, nome)
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        t0 = time.perf_counter()
        for tentativa in range(2):
            s.sendto(q, (servidor, porta))
            s.settimeout(prazo / 2)
            fim = time.perf_counter() + prazo / 2
            while time.perf_counter() < fim:
                try:
                    b, de = s.recvfrom(1500)
                except socket.timeout:
                    break
                if de[0] != servidor:
                    continue
                try:
                    ips = ler_resposta(b, ident)
                except ValueError as e:
                    return None, str(e)
                if not ips:
                    return None, "sem IP"
                return time.perf_counter() - t0, ips
        return None, "sem resposta"
    except OSError as e:
        return None, str(e)
    finally:
        s.close()


# ---------------------------------------------------------------- TLS como o relógio
def contexto():
    c = ssl.SSLContext(ssl.PROTOCOL_TLS_CLIENT)
    c.check_hostname = False
    c.verify_mode = ssl.CERT_NONE           # o relógio também não verifica (dado público)
    c.minimum_version = ssl.TLSVersion.TLSv1_2
    c.maximum_version = ssl.TLSVersion.TLSv1_2
    c.set_ciphers(CIFRA)
    return c


def conectar(ip, porta, host, ctx):
    """(sock_tls, t_tcp, t_tls)"""
    t0 = time.perf_counter()
    s = socket.create_connection((ip, porta), timeout=PRAZO)
    t1 = time.perf_counter()
    try:
        ts = ctx.wrap_socket(s, server_hostname=host, do_handshake_on_connect=False)
        ts.do_handshake()
    except Exception:
        s.close()
        raise
    return ts, t1 - t0, time.perf_counter() - t1


def ler_cabecalho(ts):
    b = b""
    while b"\r\n\r\n" not in b:
        d = ts.recv(4096)
        if not d:
            raise ConnectionError("fechada antes do cabeçalho")
        b += d
        if len(b) > 32768:
            raise ValueError("cabeçalho grande demais")
    cab, resto = b.split(b"\r\n\r\n", 1)
    return cab.decode("latin-1"), resto


def rodada_hist(ip, porta, host, ctx):
    ts, t_tcp, t_tls = conectar(ip, porta, host, ctx)
    try:
        t0 = time.perf_counter()
        ts.sendall((f"GET {CAMINHO_HIST} HTTP/1.1\r\nHost: {host}\r\nUser-Agent: BTC-Clock\r\n"
                    "Connection: close\r\n\r\n").encode())
        cab, corpo = ler_cabecalho(ts)
        status = cab.split("\r\n", 1)[0]
        if " 200" not in status:
            raise ValueError(status[:60])
        tam = None
        for lin in cab.split("\r\n")[1:]:
            k, _, v = lin.partition(":")
            if k.strip().lower() == "content-length":
                tam = int(v)
        while tam is None or len(corpo) < tam:
            d = ts.recv(16384)
            if not d:
                break
            corpo += d
        if corpo.count(b"[") < 17:           # [ externo + 16 velas
            raise ValueError("resposta sem as 16 velas")
        return t_tcp, t_tls, time.perf_counter() - t0
    finally:
        ts.close()


def rodada_ws(ip, porta, host, ctx):
    ts, t_tcp, t_tls = conectar(ip, porta, host, ctx)
    try:
        t0 = time.perf_counter()
        chave = "dGhlIHNhbXBsZSBub25jZQ=="
        ts.sendall((f"GET {CAMINHO_WS} HTTP/1.1\r\nHost: {host}:{porta}\r\nUpgrade: websocket\r\n"
                    f"Connection: Upgrade\r\nSec-WebSocket-Key: {chave}\r\nSec-WebSocket-Version: 13\r\n"
                    "User-Agent: BTC-Clock\r\n\r\n").encode())
        cab, _ = ler_cabecalho(ts)
        if " 101" not in cab.split("\r\n", 1)[0]:
            raise ValueError(cab.split("\r\n", 1)[0][:60])
        return t_tcp, t_tls, time.perf_counter() - t0
    finally:
        ts.close()


# ---------------------------------------------------------------- execução
def medir_ip(tipo, ip, porta, host, n, ctx):
    tempos, erros = [], []
    for _ in range(n):
        try:
            r = (rodada_hist if tipo == "hist" else rodada_ws)(ip, porta, host, ctx)
            tempos.append(r)
        except Exception as e:
            erros.append(f"{type(e).__name__}: {e}"[:70])
        time.sleep(0.3)
    return tempos, erros


def resumo(tempos):
    """medianas de tcp, tls, resposta e total"""
    if not tempos:
        return None
    return tuple(statistics.median(x[i] for x in tempos) for i in range(3)) + \
        (statistics.median(sum(x) for x in tempos), max(sum(x) for x in tempos))


def main():
    global PRAZO
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("-n", type=int, default=5, help="rodadas por IP (padrão 5)")
    ap.add_argument("--dns", default="9.9.9.9", help="DNS principal do relógio (padrão 9.9.9.9)")
    ap.add_argument("--roteador", default="192.168.101.1", help="DNS do roteador (padrão 192.168.101.1)")
    ap.add_argument("--max-ips", type=int, default=4, help="IPs testados por endereço (padrão 4)")
    ap.add_argument("--porta-dns", type=int, default=53, help=argparse.SUPPRESS)       # testes
    ap.add_argument("--porta-tls", type=int, default=0, help=argparse.SUPPRESS)        # testes
    ap.add_argument("--hosts", default="", help=argparse.SUPPRESS)                     # testes: h1,h2;w1:p,w2:p
    ap.add_argument("--dns-lista", default="", help=argparse.SUPPRESS)                 # testes: ip=nome,...
    a = ap.parse_args()

    hist, ws = HOSTS_HIST, HOSTS_WS
    if a.hosts:
        h, w = a.hosts.split(";")
        hist = h.split(",")
        ws = [(x.rsplit(":", 1)[0], int(x.rsplit(":", 1)[1])) for x in w.split(",")]
    dnss = [tuple(x.split("=")) for x in a.dns_lista.split(",")] if a.dns_lista else list(DNS_CONHECIDOS)
    if a.roteador and a.roteador not in [d for d, _ in dnss]:
        dnss.append((a.roteador, "roteador"))
    if a.dns not in [d for d, _ in dnss]:
        dnss.insert(0, (a.dns, "principal"))
    nome_dns = dict(dnss)
    nomes = list(dict.fromkeys(hist + [h for h, _ in ws]))
    ctx = contexto()

    p(f"Benchmark da Binance para o BTC Clock — {datetime.datetime.now():%d/%m/%Y %H:%M:%S}")
    p(f"Python {sys.version.split()[0]}, {ssl.OPENSSL_VERSION}; {a.n} rodadas por IP; "
      f"DNS principal {a.dns} ({nome_dns.get(a.dns, '?')}); cifra {CIFRA}")

    # 1. DNS ----------------------------------------------------------------
    p("\n=== 1. DNS: tempo de resposta e IP entregue (a 1ª consulta de cada nome à parte) ===")
    ips_por_dns = {}        # (dns, nome) -> [ips]
    p(f"{'DNS':<26}{'1ª (ms)':>9}{'P50 (ms)':>10}{'máx (ms)':>10}{'falhas':>8}   IP de api.binance.com")
    for d, rot in dnss:
        primeiras, demais, falhas = [], [], 0
        for nome in nomes:
            for k in range(3):
                t, r = consultar(d, nome, a.porta_dns)
                if t is None:
                    falhas += 1
                    continue
                (primeiras if k == 0 else demais).append(t)
                ips_por_dns.setdefault((d, nome), r)
        api = ips_por_dns.get((d, hist[0]), ["-"])[0]
        p(f"{d + ' (' + rot + ')':<26}{ms(statistics.median(primeiras)) if primeiras else '-':>9}"
          f"{ms(statistics.median(demais)) if demais else '-':>10}"
          f"{ms(max(primeiras + demais)) if primeiras + demais else '-':>10}{falhas:>8}   {api}")

    def ips_de(nome):
        """IPs a testar: primeiro o do DNS principal, depois os que mais DNS entregam"""
        conta = {}
        for (d, n), ips in ips_por_dns.items():
            if n == nome:
                for ip in ips:
                    conta[ip] = conta.get(ip, 0) + 1
        principal = ips_por_dns.get((a.dns, nome), [])
        if not conta:
            try:
                principal = [socket.gethostbyname(nome)]
            except OSError:
                return [], []
        ordem = list(dict.fromkeys(principal[:1] + sorted(conta, key=lambda x: -conta[x])))
        return ordem[:a.max_ips], principal

    def quem_entrega(nome, ip):
        return ", ".join(nome_dns.get(d, d) for (d, n), ips in ips_por_dns.items() if n == nome and ips and ips[0] == ip)

    # 2 e 3. Conexões ---------------------------------------------------------
    resultados = {}         # (tipo, nome, porta) -> {"rel": resumo do IP do DNS principal, "melhor": (ip, resumo)}
    for tipo, titulo, lista in (("hist", "2. Histórico (16 velas, conexão nova)", [(h, 443) for h in hist]),
                                ("ws", "3. Cotação (WebSocket até o 101)", ws)):
        p(f"\n=== {titulo}: medianas em ms ===")
        p(f"{'endereço / IP':<44}{'TCP':>6}{'TLS':>7}{'resp.':>7}{'total':>7}{'máx':>7}  DNS que entregam o IP")
        for host, porta in lista:
            porta_real = a.porta_tls or porta
            nome = host if porta == 443 else f"{host}:{porta}"
            ips, principal = ips_de(host)
            if not ips:
                p(f"{nome:<44}DNS não resolveu")
                resultados[(tipo, host, porta)] = {"rel": None, "melhor": None, "nome": nome}
                continue
            p(nome)
            melhor = None
            rel = None
            for ip in ips:
                tempos, erros = medir_ip(tipo, ip, porta_real, host, a.n, ctx)
                r = resumo(tempos)
                marca = " *" if principal and ip == principal[0] else ""
                if r:
                    p(f"  {ip + marca:<42}{ms(r[0]):>6}{ms(r[1]):>7}{ms(r[2]):>7}{ms(r[3]):>7}{ms(r[4]):>7}  "
                      f"{quem_entrega(host, ip) or '-'}")
                    if melhor is None or r[3] < melhor[1][3]:
                        melhor = (ip, r)
                    if marca or rel is None:     # o do DNS principal; sem ele, o 1º que funcionou
                        rel = r
                if erros:
                    p(f"  {ip + marca:<42}falhas {len(erros)} de {a.n}: {erros[0]}")
            resultados[(tipo, host, porta)] = {"rel": rel, "melhor": melhor, "nome": nome}
        p("  (* = IP que o DNS principal entrega: é o que o relógio usa)")

    # 4. Ordem sugerida -------------------------------------------------------
    p("\n=== 4. Ordem sugerida (total pelo IP do DNS principal) ===")
    p("No relógio os tempos são maiores (o handshake exige cálculo pesado no ESP8266), mas a ordem é a mesma.")
    for tipo, titulo in (("hist", "Histórico"), ("ws", "Cotação (WebSocket)")):
        lista = [(k, v) for k, v in resultados.items() if k[0] == tipo]
        ok = sorted([x for x in lista if x[1]["rel"]], key=lambda x: x[1]["rel"][3])
        falhos = [x for x in lista if not x[1]["rel"]]
        p(f"{titulo}:")
        for i, (k, v) in enumerate(ok, 1):
            m = v["melhor"]
            extra = ""
            if m and m[1][3] < v["rel"][3] * 0.8:
                extra = f"   (o IP {m[0]} faz {ms(m[1][3])} ms; entregue por: {quem_entrega(k[1], m[0]) or 'nenhum DNS 1º'})"
            p(f"  {i}. {v['nome']:<32}{ms(v['rel'][3]):>6} ms{extra}")
        for k, v in falhos:
            p(f"  -  {v['nome']:<32}falhou")

    nomef = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                         f"bench_binance_{datetime.datetime.now():%Y%m%d_%H%M%S}.txt")
    with open(nomef, "w", encoding="utf-8") as f:
        f.write("\n".join(saida) + "\n")
    p(f"\nRelatório gravado em {nomef}")


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        print("\ninterrompido")
