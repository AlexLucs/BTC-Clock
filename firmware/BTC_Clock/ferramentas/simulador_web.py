#!/usr/bin/env python3
# Uso: py simulador_web.py <porta> <pagina.html>; ajustes por ctl<porta>.json (atraso, podar, keepalive, n503, estavel); métricas em met<porta>.json
"""Simulador do servidor web do BTC Clock: aceita todas as conexões na hora (como a lista _unclaimed
do lwIP) e atende uma por vez (como o ESP8266WebServer), com keep-alive de 2 s ocioso (fechado se
outra conexão espera), atraso por resposta, poda opcional e 503 forçado. Registra métricas em JSON."""
import socket, threading, time, json, sys, os, select, urllib.parse
PORTA=int(sys.argv[1]); PAG=sys.argv[2]
cfg=dict(atraso=0.15, podar=0, keepalive=1, n503=0, estavel=0)
met=dict(conexoes=0, max_espera=0, cortadas=0, pedidos=[], max_simult=0)
pend=[]; lk=threading.Lock(); simult=[0]
def aceitar(ls):
    while True:
        c,_=ls.accept(); c.setsockopt(socket.SOL_SOCKET, socket.SO_LINGER, b'\x01\0\0\0\0\0\0\0')
        with lk:
            met['conexoes']+=1; pend.append(c); met['max_espera']=max(met['max_espera'],len(pend))
def ler(c,prazo):
    c.settimeout(prazo); d=b''
    while b'\r\n\r\n' not in d:
        x=c.recv(4096)
        if not x: return None
        d+=x
    cab,_,corpo=d.partition(b'\r\n\r\n'); l=cab.decode('latin1').split('\r\n')
    h={k.lower():v.strip() for k,_,v in (x.partition(':') for x in l[1:])}
    n=int(h.get('content-length',0))
    while len(corpo)<n: corpo+=c.recv(4096)
    m,cam=l[0].split(' ')[0], l[0].split(' ')[1]
    if corpo and 'urlencoded' in h.get('content-type',''): cam+=('&' if '?' in cam else '?')+corpo.decode()   # 0.8.6: parâmetros no corpo
    return m, cam, h
def resp(c,cod,tipo,corpo,ka):
    if isinstance(corpo,str): corpo=corpo.encode()
    txt={200:'OK',503:'Service Unavailable',404:'Not Found',400:'Bad Request',409:'Conflict',502:'Bad Gateway'}[cod]
    c.sendall(f"HTTP/1.1 {cod} {txt}\r\nContent-Type: {tipo}\r\nContent-Length: {len(corpo)}\r\nConnection: {'keep-alive' if ka else 'close'}\r\n\r\n".encode()+corpo)
STATUS=dict(versao='BTC Clock 0.8.0',estavel=0,atu_chave='fdaec416ab0659cd',par='BTC/BRL',princ='BTCBRL',graf='6h:BTCBRL,1d:BTCBRL',ws_sonda_s=20,par_d0='BTC/BRL · R$ 334.213 · -0,87% · 1.234 cotações',cfg='salva',cfg_igual=1,wifi_cfg='MinhaRede',protecao='Próxima passada em 180 min.',cpu_medida=80,cpu_mhz=80,brilho=60,brilho_ef=60,
 dur_principal=13,dur_grafico=30,prot_min=60,prot_s=3,ws_pref=0,hist_pref=0,dns_ip='9.9.9.9',liga_principal=1,var_dia_liga=1,intercalar=1,
 periodos='6h, 7d',liga_grafico=1,prot_liga=1,cotacao='R$ 334.213',idade_s=1,hora='29/11 20:00:00',ntp=1,heap_oom=0,web_recusa='por memória 0 · conexões a mais cortadas 0',
 # 0.7.2: atualização
 atu_estado='nova',atu_inst='0.7.5 instalada (antes 0.7.4)',atu_versao='0.7.6',atu_notas='Instalação pelo GitHub',atu_publicado='2026-12-05T18:00:00Z',atu_tamanho=497152,atu_cabe=1,
 atu_liga=1,atu_auto=1,atu_auto_txt='instalação automática da 0.7.6 entre 02:00 e 05:00',atu_teste=1,atu_verificando=0,atu_ultima='01/12 18:00',atu_proxima='em ~23 h (na passada da proteção de tela)',
 atu_det='3 verificação(ões) · 0 falha(s) · última em 6120 ms (handshake GitHub 2140 ms) · chave fdaec416ab0659cd',travas=0)
# 0.7.7: telas (mesma regra do firmware: até 3 pares diferentes somando Principal e gráficos)
def api_telas(rota,q):
    if rota=='/api/principal':
        p=[x.strip().upper() for x in q.get('pares',[''])[0].split(',') if x.strip()]
        if not 1<=len(p)<=3: return 400,'escolha de 1 a 3'
        if len(set(p))<len(p): return 409,'par repetido na Principal'
        g=[x.split(':')[1] for x in STATUS['graf'].split(',') if x]
        if len(set(p+g))>3: return 409,'no máximo 3 pares diferentes ao mesmo tempo (somando a Principal e os gráficos)'
        STATUS['princ']=','.join(p); return 200,'ok'
    g=[x.strip() for x in q.get('g',[''])[0].split(',') if x.strip()]
    if not 1<=len(g)<=3: return 400,'escolha de 1 a 3'
    if len(set(g))<len(g): return 409,'gráfico repetido (mesmo período e mesmo par)'
    if len(set(STATUS['princ'].split(',')+[x.split(':')[1] for x in g]))>3: return 409,'no máximo 3 pares diferentes ao mesmo tempo (somando a Principal e os gráficos)'
    ordem=['1h','2h','4h','6h','12h','1d','3d','7d']
    g=sorted(g,key=lambda x:ordem.index(x.split(':')[0])); STATUS['graf']=','.join(g); return 200,'ok'
AJUSTES={'/api/rodizio':{'principal':('dur_principal',int),'grafico':('dur_grafico',int),'lp':('liga_principal',int),
                          'lg':('liga_grafico',int),'int':('intercalar',int),'vd':('var_dia_liga',int)},
         '/api/brilho':{'val':('brilho',int)},'/api/protecao':{'liga':('prot_liga',int),'min':('prot_min',int)},
         '/api/cpu':{'mhz':('cpu_mhz',int)},'/api/servidores':{'ws':('ws_pref',int),'hist':('hist_pref',int)},
         '/api/atualizacao':{'liga':('atu_liga',int),'auto':('atu_auto',int)}}
def atender(c):
    while True:
        r=ler(c,5)
        if not r: c.close(); return
        met_,cam,h=r; ka=cfg['keepalive'] and h.get('connection','').lower()!='close'
        with lk:
            if pend: ka=False             # outro esperando: sem keep-alive
        simult[0]+=1; met['max_simult']=max(met['max_simult'],simult[0])
        time.sleep(cfg['atraso'])
        rota=cam.split('?')[0]; met['pedidos'].append([round(time.time(),3),met_,cam])
        if cfg['n503']>0 and rota!='/':
            cfg['n503']-=1; resp(c,503,'text/plain; charset=utf-8','relógio com pouca memória; tente de novo',ka)
        elif rota=='/': resp(c,200,'text/html; charset=utf-8',open(PAG,'rb').read(),ka)
        elif met_=='GET' and rota.startswith('/api/') and rota not in ('/api/status','/api/log'):   # 0.8.6: GET só lê
            resp(c,404,'text/plain','não encontrado',ka)
        elif rota=='/api/status':                    # 0.8.0: variante pelo ctl (estavel=1)
            st=dict(STATUS); st['estavel']=cfg['estavel']
            if not cfg['estavel']: st['versao']+=' dev'
            resp(c,200,'application/json',json.dumps(st),ka)
        elif rota=='/api/log': resp(c,200,'text/plain; charset=utf-8','[29/11 20:00:00] linha\n',ka)
        elif rota=='/api/senha': resp(c,200,'text/plain; charset=utf-8','abcd-efgh-jkmn',ka)
        elif rota in ('/api/principal','/api/graficos'):
            cod,t=api_telas(rota,urllib.parse.parse_qs(cam.partition('?')[2])); resp(c,cod,'text/plain; charset=utf-8',t,ka)
        elif rota=='/api/dns':
            ip=urllib.parse.parse_qs(cam.partition('?')[2]).get('ip',[''])[0]; STATUS['dns_ip']=ip or '9.9.9.9'
            resp(c,200,'text/plain; charset=utf-8',(ip or '9.9.9.9')+' respondeu em 40 ms; em uso',ka)
        elif rota in AJUSTES:                        # 0.8.0: aplica ao status, como o relógio (o eco reflete a mudança)
            q=urllib.parse.parse_qs(cam.partition('?')[2])
            for arg,(chave,conv) in AJUSTES[rota].items():
                if arg in q: STATUS[chave]=conv(q[arg][0])
            resp(c,200,'text/plain; charset=utf-8','ok',ka)
        elif rota=='/api/redes': resp(c,200,'application/json','[{"ssid":"MinhaRede","rssi":-40,"canal":6,"aberta":false}]',ka)
        elif rota=='/api/wifi':                      # 0.8.7: responde, some durante o teste e volta com o resultado
            q=urllib.parse.parse_qs(cam.partition('?')[2]); n=q.get('ssid',[''])[0]
            resp(c,200,'text/plain; charset=utf-8','testando a nova rede por até 25 s; se não conectar, volta à anterior',False); c.close()
            time.sleep(cfg.get('teste_wifi',6)); simult[0]-=1
            STATUS['wifi_troca']=n+(' não conectou; mantida a anterior (19/12 09:56)' if q.get('senha',[''])[0].startswith('errada') else ' conectada pela página em 19/12 10:02'); return
        elif rota=='/api/salvar': resp(c,200,'text/plain; charset=utf-8','salva',ka)
        elif rota.startswith('/api/'): resp(c,200,'text/plain; charset=utf-8','',ka)
        else: resp(c,404,'text/plain','não encontrado',ka)
        simult[0]-=1
        if not ka: c.close(); return
        t0=time.time()                    # ocioso até 2 s; outro cliente esperando encerra
        while time.time()-t0<2:
            if select.select([c],[],[],0.05)[0]: break
            with lk:
                if pend: c.close(); return
        else: c.close(); return
def trabalhar():
    while True:
        with lk:
            if cfg['podar'] and len(pend)>cfg['podar']:
                for x in pend[cfg['podar']:]: x.close(); met['cortadas']+=1   # SO_LINGER 0 = RST
                del pend[cfg['podar']:]
            c=pend.pop(0) if pend else None
        if c:
            try: atender(c)
            except Exception: c.close()
        else: time.sleep(0.01)
ls=socket.socket(); ls.setsockopt(socket.SOL_SOCKET,socket.SO_REUSEADDR,1); ls.bind(('127.0.0.1',PORTA)); ls.listen(64)
threading.Thread(target=aceitar,args=(ls,),daemon=True).start(); threading.Thread(target=trabalhar,daemon=True).start()
# controle por arquivo: ctl.json com cfg; met gravado em met.json
d=os.path.dirname(os.path.abspath(__file__))
while True:
    try: cfg.update(json.load(open(f'{d}/ctl{PORTA}.json'))); os.remove(f'{d}/ctl{PORTA}.json')
    except Exception: pass
    with lk: json.dump(met,open(f'{d}/met{PORTA}.tmp','w'))
    os.replace(f'{d}/met{PORTA}.tmp',f'{d}/met{PORTA}.json')
    time.sleep(0.05)
