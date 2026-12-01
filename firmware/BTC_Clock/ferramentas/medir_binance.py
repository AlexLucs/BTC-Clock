#!/usr/bin/env python3
"""Mede, no PC, o que o relógio recebe da Binance: o tamanho de cada bloco (registro) TLS.

O relógio (BearSSL) só aceita um registro TLS que caiba inteiro no buffer de recepção
(6, 8 ou 16 KB). Este script repete o pedido do relógio (TLS 1.2, mesmos cabeçalhos, mesma
URL do histórico) e anota o tamanho de cada registro recebido, no handshake e na resposta,
para cada endereço IP de cada servidor e para várias quantidades de velas por pedido.
Também testa quais conjuntos de cifras cada servidor aceita (base para um TLS mais enxuto).

Só biblioteca padrão. Uso (PowerShell 7, na pasta do script):
    py medir_binance.py              # 3 repetições por IP
    py medir_binance.py -n 10        # mais repetições (os servidores variam entre conexões)
    py medir_binance.py --sem-cifras # pula o teste de cifras
Grava também medicao_binance_AAAAMMDD_HHMMSS.txt ao lado do script: mande esse arquivo.
"""
import argparse
import datetime
import os
import socket
import ssl
import sys
import time

# Os mesmos do firmware (0.5.3: os preferidos são escolhidos na página do relógio)
HOSTS_HIST = ["api.binance.com", "api-gcp.binance.com", "data-api.binance.vision",
              "api1.binance.com", "api2.binance.com", "api3.binance.com", "api4.binance.com"]
HOSTS_WS = [("data-stream.binance.vision", 443), ("stream.binance.com", 9443), ("stream.binance.com", 443)]
LIMITES = [5, 10, 16, 20, 40, 75]      # velas por pedido (o relógio pede 16 por página desde a 0.5.0)
INTERVALO = "5m"
PORTA_HIST = 443                       # (trocável nos testes)
TIPOS = {20: "ChangeCipherSpec", 21: "Alerta", 22: "Handshake", 23: "Dados"}
# Cifras TLS 1.2 que o relógio (BearSSL, ssl=all) pode oferecer, nos nomes do OpenSSL
CIFRAS = [
    "ECDHE-ECDSA-AES128-GCM-SHA256", "ECDHE-RSA-AES128-GCM-SHA256",
    "ECDHE-ECDSA-AES256-GCM-SHA384", "ECDHE-RSA-AES256-GCM-SHA384",
    "ECDHE-ECDSA-CHACHA20-POLY1305", "ECDHE-RSA-CHACHA20-POLY1305",
    "ECDHE-ECDSA-AES128-SHA256", "ECDHE-RSA-AES128-SHA256",
    "ECDHE-ECDSA-AES128-SHA", "ECDHE-RSA-AES128-SHA",
    "AES128-GCM-SHA256", "AES128-SHA256", "AES128-SHA",
]
saida = []


def p(texto=""):
    print(texto)
    saida.append(texto)


class Registros:
    """Separa o fluxo bruto recebido em registros TLS (5 bytes de cabeçalho + conteúdo)."""
    def __init__(self):
        self.buf = b""
        self.lista = []                    # (fase, tipo, tamanho do conteúdo)
        self.fase = "handshake"

    def alimentar(self, dados):
        self.buf += dados
        while len(self.buf) >= 5:
            tam = int.from_bytes(self.buf[3:5], "big")
            if len(self.buf) < 5 + tam:
                break
            self.lista.append((self.fase, self.buf[0], tam))
            self.buf = self.buf[5 + tam:]


def contexto(cifras=None):
    ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_CLIENT)
    ctx.check_hostname = False
    ctx.verify_mode = ssl.CERT_NONE        # como o setInsecure() do relógio
    ctx.minimum_version = ssl.TLSVersion.TLSv1_2
    ctx.maximum_version = ssl.TLSVersion.TLSv1_2
    ctx.set_ciphers(cifras or "ECDHE+AESGCM:ECDHE+CHACHA20:ECDHE+AES:RSA+AESGCM:RSA+AES:@SECLEVEL=0")
    return ctx


class Sessao:
    def __init__(self, ip, porta, host, ctx, prazo=10):
        self.sock = socket.create_connection((ip, porta), timeout=prazo)
        self.inc, self.out = ssl.MemoryBIO(), ssl.MemoryBIO()
        self.obj = ctx.wrap_bio(self.inc, self.out, server_hostname=host)
        self.reg = Registros()
        t0 = time.perf_counter()
        while True:
            try:
                self.obj.do_handshake()
                break
            except ssl.SSLWantReadError:
                self._enviar()
                self._receber()
        self._enviar()
        self.handshake_ms = (time.perf_counter() - t0) * 1000
        self.reg.fase = "resposta"

    def _enviar(self):
        d = self.out.read()
        if d:
            self.sock.sendall(d)

    def _receber(self):
        d = self.sock.recv(65536)
        if not d:
            raise ConnectionError("conexão fechada pelo servidor")
        self.reg.alimentar(d)
        self.inc.write(d)

    def pedir(self, texto):
        self.obj.write(texto.encode())
        self._enviar()

    def ler_http(self):
        """Lê uma resposta HTTP inteira (Content-Length ou chunked). Devolve (status, cab, corpo)."""
        dados = b""
        while True:
            try:
                bloco = self.obj.read(65536)
                if not bloco:
                    raise ConnectionError("conexão fechada no meio da resposta")
                dados += bloco
            except ssl.SSLWantReadError:
                self._receber()
                continue
            fim_cab = dados.find(b"\r\n\r\n")
            if fim_cab < 0:
                continue
            cab = dados[:fim_cab].decode("latin-1")
            corpo = dados[fim_cab + 4:]
            linhas = cab.split("\r\n")
            status = int(linhas[0].split()[1])
            campos = {l.split(":", 1)[0].strip().lower(): l.split(":", 1)[1].strip() for l in linhas[1:] if ":" in l}
            if "content-length" in campos:
                if len(corpo) >= int(campos["content-length"]):
                    return status, fim_cab + 4, corpo[:int(campos["content-length"])]
            elif "chunked" in campos.get("transfer-encoding", "").lower():
                if corpo.endswith(b"0\r\n\r\n"):
                    return status, fim_cab + 4, corpo
            else:
                return status, fim_cab + 4, corpo

    def fechar(self):
        try:
            self.sock.close()
        except OSError:
            pass


def ips(host, porta=443):
    try:
        return sorted({a[4][0] for a in socket.getaddrinfo(host, porta, socket.AF_INET, socket.SOCK_STREAM)})
    except socket.gaierror as e:
        p(f"  DNS falhou para {host}: {e}")
        return []


def resumo_registros(lista, fase):
    tams = [t for f, tipo, t in lista if f == fase]
    return (max(tams) if tams else 0), tams


def buffer_minimo(tam):
    return tam + 5                          # o registro inteiro, com o cabeçalho de 5 bytes


def medir_historico(host, repeticoes, resultados):
    p(f"\n=== Histórico: {host} ===")
    for ip in ips(host, PORTA_HIST)[:4]:
        for r in range(repeticoes):
            try:
                s = Sessao(ip, PORTA_HIST, host, contexto())
            except Exception as e:
                p(f"  {ip}  conexão falhou: {e}")
                continue
            hs_max, hs = resumo_registros(s.reg.lista, "handshake")
            cifra = s.obj.cipher()[0]
            p(f"  {ip}  rep {r + 1}  cifra {cifra}  handshake {s.handshake_ms:.0f} ms  registros do handshake {hs}  (maior {hs_max} B)")
            resultados.append((host, ip, "handshake", hs_max))
            try:
                for lim in LIMITES:
                    n0 = len(s.reg.lista)
                    s.pedir(f"GET /api/v3/klines?symbol=BTCBRL&interval={INTERVALO}&limit={lim} HTTP/1.1\r\nHost: {host}\r\n"
                            "User-Agent: BTC-Clock\r\nAccept: application/json\r\nConnection: keep-alive\r\n\r\n")
                    st, ncab, corpo = s.ler_http()
                    novos = [t for f, tipo, t in s.reg.lista[n0:] if tipo == 23]
                    mx = max(novos) if novos else 0
                    p(f"      {lim:3d} velas: HTTP {st}, cabeçalho {ncab} B, corpo {len(corpo)} B ({len(corpo) // max(lim, 1)} B/vela)"
                      f"  registros {novos}  maior {mx} B  -> buffer mínimo {buffer_minimo(mx)} B")
                    resultados.append((host, ip, f"{lim} velas", mx))
            except Exception as e:
                p(f"      resposta falhou: {e}")
            s.fechar()


def medir_ws(host, porta, repeticoes, resultados):
    p(f"\n=== WebSocket: {host}:{porta} (handshake TLS e resposta 101) ===")
    for ip in ips(host, porta)[:4]:
        for r in range(repeticoes):
            try:
                s = Sessao(ip, porta, host, contexto())
                hs_max, hs = resumo_registros(s.reg.lista, "handshake")
                n0 = len(s.reg.lista)
                s.pedir(f"GET /stream?streams=btcbrl@miniTicker/btcbrl@kline_{INTERVALO} HTTP/1.1\r\nHost: {host}:{porta}\r\n"
                        "Upgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\n"
                        "Sec-WebSocket-Version: 13\r\nUser-Agent: BTC-Clock\r\n\r\n")
                fim = time.time() + 6                  # 6 s de mensagens
                s.sock.settimeout(1)
                while time.time() < fim:
                    try:
                        s.obj.read(65536)
                    except ssl.SSLWantReadError:
                        try:
                            s._receber()
                        except socket.timeout:
                            pass
                dados = [t for f, tipo, t in s.reg.lista[n0:] if tipo == 23]
                p(f"  {ip}  rep {r + 1}  cifra {s.obj.cipher()[0]}  handshake {s.handshake_ms:.0f} ms  "
                  f"maior registro: handshake {hs_max} B, dados em 6 s {max(dados) if dados else 0} B ({len(dados)} registros)")
                resultados.append((host, ip, "handshake", hs_max))
                resultados.append((host, ip, "stream", max(dados) if dados else 0))
                s.fechar()
            except Exception as e:
                p(f"  {ip}  falhou: {e}")


def tipo_chave(der):
    if bytes.fromhex("06092a864886f70d010101") in der:
        return "RSA"
    if bytes.fromhex("06072a8648ce3d0201") in der:
        return "ECDSA"
    return "?"


def medir_cifras(hosts):
    p("\n=== Cifras TLS 1.2 aceitas (uma por vez) ===")
    for host, porta in hosts:
        lista = ips(host, porta)
        if not lista:
            continue
        aceitas = []
        chave = "?"
        for c in CIFRAS:
            try:
                s = Sessao(lista[0], porta, host, contexto(c + ":@SECLEVEL=0"), prazo=6)
                chave = tipo_chave(s.obj.getpeercert(binary_form=True) or b"")
                aceitas.append(c)
                s.fechar()
            except Exception:
                pass
        p(f"  {host}:{porta}  certificado {chave}  aceita: {', '.join(aceitas) if aceitas else 'nenhuma da lista'}")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("-n", type=int, default=3, help="repetições por IP (padrão 3)")
    ap.add_argument("--sem-cifras", action="store_true", help="não testa as cifras")
    a = ap.parse_args()
    p(f"Medição da Binance para o BTC Clock — {datetime.datetime.now():%d/%m/%Y %H:%M:%S}, Python {sys.version.split()[0]}, {ssl.OPENSSL_VERSION}")
    res = []
    for h in HOSTS_HIST:
        medir_historico(h, a.n, res)
    for h, porta in HOSTS_WS:
        medir_ws(h, porta, max(1, a.n // 2), res)
    if not a.sem_cifras:
        medir_cifras([(h, 443) for h in HOSTS_HIST] + HOSTS_WS)
    p("\n=== Resumo: maior registro TLS visto (buffer mínimo = registro + 5 B) ===")
    ordem = lambda k: (0, 0) if k == "handshake" else (2, 0) if k == "stream" else (1, int(k.split()[0]))
    chaves = sorted({(h, k) for h, ip, k, t in res}, key=lambda x: (x[0], ordem(x[1])))
    for h, k in chaves:
        mx = max(t for hh, ip, kk, t in res if hh == h and kk == k)
        p(f"  {h:28s} {k:12s} {mx:6d} B  -> buffer mínimo {buffer_minimo(mx):6d} B ({buffer_minimo(mx) / 1024:.1f} KB)")
    nome = os.path.join(os.path.dirname(os.path.abspath(__file__)), f"medicao_binance_{datetime.datetime.now():%Y%m%d_%H%M%S}.txt")
    with open(nome, "w", encoding="utf-8") as f:
        f.write("\n".join(saida) + "\n")
    print(f"\nRelatório gravado em {nome}")


if __name__ == "__main__":
    main()
