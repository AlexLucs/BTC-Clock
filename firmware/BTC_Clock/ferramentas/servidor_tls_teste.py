"""Servidores TLS 1.2 locais para o teste_tls.cpp (só biblioteca padrão + openssl na linha de comando).
9441: P-256 (0.7.8; era X25519); 9446: só X25519 (recusa); 9442: P-256; 9443: só AES-CBC; 9444: cadeia de 3 certificados (~3,7 KB, como a Binance).
O OpenSSL respeita o MFLN pedido pela BearSSL (a Binance não): "GET /grande" manda o
cabeçalho de um registro de 9000 B direto no socket, como faria um servidor que ignora o MFLN.
GET /<n> devolve n bytes 'abc...' com keep-alive; cada resposta vai num registro TLS só (como a Binance)."""
import os, ssl, socket, subprocess, sys, tempfile, threading

d = tempfile.mkdtemp()
def sh(c): subprocess.run(c, shell=True, check=True, cwd=d, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
sh("openssl req -x509 -newkey rsa:2048 -nodes -keyout k.pem -out c.pem -days 2 -subj /CN=teste")
# cadeia: raiz -> intermediária -> folha (RSA 4096 para engordar, como a Binance)
sh("openssl req -x509 -newkey rsa:4096 -nodes -keyout raiz.key -out raiz.pem -days 2 -subj /CN=raiz")
sh("openssl req -newkey rsa:4096 -nodes -keyout int.key -out int.csr -subj /CN=intermediaria")
open(os.path.join(d, "ext.cnf"), "w").write("basicConstraints=CA:TRUE\n")
sh("openssl x509 -req -in int.csr -CA raiz.pem -CAkey raiz.key -CAcreateserial -out int.pem -days 2 -extfile ext.cnf")
sh("openssl req -newkey rsa:2048 -nodes -keyout folha.key -out folha.csr -subj /CN=teste")
sh("openssl x509 -req -in folha.csr -CA int.pem -CAkey int.key -CAcreateserial -out folha.pem -days 2")
# 0.7.2: cadeia como a do github.com: folha RSA-4096 + 2 intermediárias RSA-4096 (~5,1 KB)
sh("openssl req -newkey rsa:4096 -nodes -keyout int2.key -out int2.csr -subj /CN=intermediaria-2-com-nome-longo-para-engordar-a-cadeia")
sh("openssl x509 -req -in int2.csr -CA int.pem -CAkey int.key -CAcreateserial -out int2.pem -days 2 -extfile ext.cnf")
sh("openssl req -newkey rsa:4096 -nodes -keyout gh.key -out gh.csr -subj /CN=github.com")
sh("openssl x509 -req -in gh.csr -CA int2.pem -CAkey int2.key -CAcreateserial -out gh.pem -days 2")
open(os.path.join(d, "cadeia_gh.pem"), "w").write(open(os.path.join(d, "gh.pem")).read() + open(os.path.join(d, "int2.pem")).read() + open(os.path.join(d, "int.pem")).read())
open(os.path.join(d, "cadeia.pem"), "w").write(open(os.path.join(d, "folha.pem")).read() + open(os.path.join(d, "int.pem")).read() + open(os.path.join(d, "raiz.pem")).read())

def atender(con):
    try:
        buf = b""
        while True:
            dado = con.recv(4096)
            if not dado: return
            buf += dado
            while b"\r\n\r\n" in buf:
                req, buf = buf.split(b"\r\n\r\n", 1)
                alvo = req.split()[1][1:]
                if alvo.startswith(b"redir"):     # 0.7.2: 302 com cabeçalho de ~5,8 KB (como o github.com)
                    loc = b"https://release-assets.githubusercontent.com/x?" + b"a" * 900
                    cab = b"HTTP/1.1 302 Found\r\nContent-Length: 0\r\nContent-Security-Policy: " + b"c" * 3500 + \
                          b"\r\nLocation: " + loc + b"\r\nX-Outro: " + b"z" * 1200 + b"\r\n\r\n"
                    con.sendall(cab)
                    continue
                if alvo.startswith(b"grande"):   # cabeçalho de um registro de 9000 B, direto no socket
                    os.write(con.fileno(), bytes([23, 3, 3, 9000 >> 8, 9000 & 255]) + b"x" * 64)
                    return
                n = int(alvo)
                corpo = bytes(ord("a") + i % 26 for i in range(n))
                con.sendall(b"HTTP/1.1 200 OK\r\nContent-Length: %d\r\n\r\n" % n + corpo)   # um registro
    except Exception:
        pass
    finally:
        con.close()

def servidor(porta, curva=None, cifras="ECDHE-RSA-AES128-GCM-SHA256", cert="c.pem", chave="k.pem"):
    ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    ctx.minimum_version = ctx.maximum_version = ssl.TLSVersion.TLSv1_2
    ctx.load_cert_chain(os.path.join(d, cert), os.path.join(d, chave))
    ctx.set_ciphers(cifras)
    if curva: ctx.set_ecdh_curve(curva)
    s = socket.socket(); s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1); s.bind(("127.0.0.1", porta)); s.listen(8)
    def laco():
        while True:
            c, _ = s.accept()
            try: t = ctx.wrap_socket(c, server_side=True)
            except Exception: c.close(); continue
            threading.Thread(target=atender, args=(t,), daemon=True).start()
    threading.Thread(target=laco, daemon=True).start()

servidor(9441, "prime256v1")             # 0.7.8: o cliente só oferece P-256
servidor(9442, "prime256v1")
servidor(9443, None, "ECDHE-RSA-AES128-SHA256:AES128-SHA")
servidor(9444, "prime256v1", cert="cadeia.pem", chave="folha.key")
servidor(9445, "prime256v1", cert="cadeia_gh.pem", chave="gh.key")
servidor(9446, "X25519")                 # 0.7.8: só X25519 → o cliente deve recusar sem travar
print("pronto", flush=True)
threading.Event().wait()
