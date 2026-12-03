#!/usr/bin/env python3
# Uso: py simulador_web.py <porta> <pagina.html>; ajustes por ctl<porta>.json (atraso, podar, keepalive, n503); métricas em met<porta>.json
"""Simulador do servidor web do BTC Clock: aceita todas as conexões na hora (como a lista _unclaimed
do lwIP) e atende uma por vez (como o ESP8266WebServer), com keep-alive de 2 s ocioso (fechado se
outra conexão espera), atraso por resposta, poda opcional e 503 forçado. Registra métricas em JSON."""
import socket, threading, time, json, sys, os, select, urllib.parse
PORTA=int(sys.argv[1]); PAG=sys.argv[2]
cfg=dict(atraso=0.15, podar=0, keepalive=1, n503=0)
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
    return l[0].split(' ')[0], l[0].split(' ')[1], h
def resp(c,cod,tipo,corpo,ka):
    if isinstance(corpo,str): corpo=corpo.encode()
    txt={200:'OK',503:'Service Unavailable',404:'Not Found',400:'Bad Request',409:'Conflict',502:'Bad Gateway'}[cod]
    c.sendall(f"HTTP/1.1 {cod} {txt}\r\nContent-Type: {tipo}\r\nContent-Length: {len(corpo)}\r\nConnection: {'keep-alive' if ka else 'close'}\r\n\r\n".encode()+corpo)
STATUS=dict(versao='BTC Clock 0.7.6',par='BTC/BRL',pares='BTCBRL,,',pares_idx='000000000',par_d0='BTC/BRL · R$ 334.213 · -0,87% · 1.234 cotações',cfg='salva',cfg_igual=1,wifi_cfg='MinhaRede',protecao='Próxima passada em 180 min.',cpu_medida=80,cpu_mhz=80,brilho=60,brilho_ef=60,
 dur_principal=13,dur_grafico=30,prot_min=60,prot_s=3,ws_pref=0,hist_pref=0,dns_ip='9.9.9.9',liga_principal=1,var_dia_liga=1,intercalar=1,
 periodos='6h, 7d',liga_grafico=1,prot_liga=1,cotacao='R$ 334.213',idade_s=1,hora='29/11 20:00:00',ntp=1,heap_oom=0,web_recusa='por memória 0 · conexões a mais cortadas 0',
 # 0.7.2: atualização
 atu_estado='nova',atu_inst='0.7.5 instalada (antes 0.7.4)',atu_versao='0.7.6',atu_notas='Instalação pelo GitHub',atu_publicado='2026-12-05T18:00:00Z',atu_tamanho=497152,atu_cabe=1,
 atu_liga=1,atu_auto=1,atu_auto_txt='instalação automática da 0.7.6 entre 02:00 e 05:00',atu_teste=0,atu_verificando=0,atu_ultima='01/12 18:00',atu_proxima='em ~23 h (na passada da proteção de tela)',
 atu_det='3 verificação(ões) · 0 falha(s) · última em 6120 ms (handshake GitHub 2140 ms) · chave fdaec416ab0659cd',travas=0)
# 0.7.6: pares (mesma regra do firmware: até 3 diferentes nas telas em uso; ordem dos períodos do firmware)
FWP=['4h','6h','1d','3d','1h','12h','2h','7d']
def api_par(q):
    t=q.get('tela',[''])[0]; sim=q.get('s',[''])[0].upper()
    if not (5<=len(sim)<=15 and sim.isalnum()): return 400,'símbolo inválido (ex.: XRPBRL)'
    marc=[x.strip() for x in STATUS['periodos'].split(',')]
    if t=='p': i=0
    elif t in FWP:
        if t not in marc: return 409,'marque o período antes de escolher o par dele'
        i=1+FWP.index(t)
    else: return 400,'tela desconhecida'
    tab=STATUS['pares'].split(','); idx=[int(c) for c in STATUS['pares_idx']]
    usada=[True]+[FWP[k] in marc for k in range(8)]
    if tab[idx[i]]==sim: return 200,'ok'
    em=set(idx[k] for k in range(9) if k!=i and usada[k])
    if sim in tab: idx[i]=tab.index(sim)
    else:
        livre=[k for k in range(3) if k not in em]
        if not livre: return 409,'no máximo 3 pares diferentes ao mesmo tempo (entre a Principal e os gráficos)'
        tab[livre[0]]=sim; idx[i]=livre[0]
    idx=[idx[k] if usada[k] else idx[0] for k in range(9)]
    STATUS['pares']=','.join(tab); STATUS['pares_idx']=''.join(map(str,idx)); return 200,'ok'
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
        elif rota=='/api/status': resp(c,200,'application/json',json.dumps(STATUS),ka)
        elif rota=='/api/log': resp(c,200,'text/plain; charset=utf-8','[29/11 20:00:00] linha\n',ka)
        elif rota=='/api/senha': resp(c,200,'text/plain; charset=utf-8','abcd-efgh-jkmn',ka)
        elif rota=='/api/par':
            cod,t=api_par(urllib.parse.parse_qs(cam.partition('?')[2])); resp(c,cod,'text/plain; charset=utf-8',t,ka)
        elif rota=='/api/periodo':
            STATUS['periodos']=', '.join(urllib.parse.parse_qs(cam.partition('?')[2]).get('p',[''])[0].split(',')); resp(c,200,'text/plain; charset=utf-8','ok',ka)
        elif rota=='/api/dns':
            ip=urllib.parse.parse_qs(cam.partition('?')[2]).get('ip',[''])[0]; STATUS['dns_ip']=ip or '9.9.9.9'
            resp(c,200,'text/plain; charset=utf-8',(ip or '9.9.9.9')+' respondeu em 40 ms; em uso',ka)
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
