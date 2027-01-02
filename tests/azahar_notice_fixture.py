#!/usr/bin/env python3
"""Loopback-only Azahar interactive QA. Neutral packets, no public authentication."""
import argparse, pathlib, select, socket, struct, time
from mc_fixture_779 import fixture, frame, vi, read_packet
from mc_terrain_fixture import section

def text(s):
    b=s.encode("ascii")
    return bytes([8])+struct.pack(">H",len(b))+b

def slot(item,count=1):
    return vi(count)+vi(item)+bytes(2) if count else bytes(1)

def peer(c,t,join,command):
    def send(pid,p=b""):c.sendall(frame(pid,p,t))
    data=[]
    for sy in range(-4,20):
        ids=[0]*4096
        if sy==3:
            ids[15*256:]=[4]*256
        if sy==4:
            for y in range(3):ids[y*256+10*16+8]=7
        data.append(section(ids))
    blocks=b"".join(data)
    send(51,join)
    send(47,struct.pack(">ii",0,0)+vi(0)+vi(len(blocks))+blocks+bytes(7))
    send(74,vi(42)+struct.pack(">ddddddffi",8.5,64.,8.5,0.,0.,0.,0.,0.,0))
    send(107,struct.pack(">f",18.5)+vi(15)+struct.pack(">f",2.0))
    inv=[slot(0,0)]*46
    inv[9]=slot(2,5);inv[36]=slot(3,8);inv[37]=slot(4,4);inv[38]=slot(7,3)
    send(19,vi(0)+vi(4)+vi(46)+b"".join(inv)+slot(0,0))
    send(1,vi(9)+bytes(16)+vi(7)+struct.pack(">ddd",9.5,64.,10.5)+bytes(4)+vi(0))
    send(118,struct.pack(">iii",0,1200,0))
    send(115,text("Choose a server"))
    send(117,text("Welcome to QA"))
    send(125,text("Local neutral fixture")+bytes(1))
    print("world and title sent",flush=True)
    deadline=time.monotonic()+240
    last=None
    seen=set()
    next_bar=0
    bar=True
    valid_menu=False
    chest_state=1
    carrying=False
    c.settimeout(4)
    while time.monotonic()<deadline:
        now=time.monotonic()
        if bar and now>=next_bar:
            send(90,text("Action bar: QA lobby"))
            next_bar=now+1.5
        try:op=command.read_text().strip()
        except OSError:op="idle"
        if op!=last:
            last=op
            if op=="clear":
                send(15,bytes([1]));bar=False
                send(125,text("Titles cleared")+bytes(1))
                print("clear and chat sent",flush=True)
            elif op=="chat":
                send(125,bytes.fromhex("0a090005657874726108000000010006706c6179657208000474657874000857656c636f6d65200000"))
                print("rich ordinary chat sent",flush=True)
            elif op=="show":
                send(118,struct.pack(">iii",0,1200,0))
                send(115,text("Choose a server"));send(117,text("Welcome to QA"))
                bar=True
            elif op in ("menu","unknown_menu"):
                valid_menu=op=="menu";chest_state=1;carrying=False
                send(61,vi(4)+vi(5 if valid_menu else 2)+text("QA double chest" if valid_menu else "QA unknown menu"))
                slots=[slot(0,0)]*(90 if valid_menu else 54)
                slots[0]=slot(4,3);slots[26]=slot(7,2);slots[53]=slot(3,8)
                send(19,vi(4)+vi(chest_state)+vi(len(slots))+b"".join(slots)+slot(0,0))
                print("valid chest sent" if valid_menu else "unknown menu sent",flush=True)
            elif op=="stop":return
        if not select.select([c],[],[],.10)[0]:continue
        try:pid,payload=read_packet(c,t)
        except RuntimeError as err:
            if str(err)=="EOF":return
            raise
        if pid not in seen:
            seen.add(pid);print("first client packet",pid,"bytes",len(payload),flush=True)
        if pid in (18,19,41,54):
            print("interaction",pid,payload.hex(),flush=True)
        if pid==54 and len(payload)==2:
            send(108,vi(int.from_bytes(payload,"big")))
        if pid==19:
            send(18,payload);valid_menu=False
        if pid==18:
            # Only these two exact neutral left-click transactions are accepted.
            # The peer, not the client, owns the state and cursor corrections.
            prefix=vi(4)+vi(chest_state)+bytes([0,0,0,0,1,0,0])
            expected=prefix+(bytes([1,4,3,0,0,0]) if carrying else bytes([0,1,4,3,0,0]))
            if valid_menu and payload==expected:
                carrying=not carrying;chest_state+=1
                send(21,vi(4)+vi(chest_state)+bytes(2)+(slot(0,0) if carrying else slot(4,3)))
                send(99,slot(4,3) if carrying else slot(0,0))
                print("PASS authoritative chest pickup" if carrying else "PASS authoritative chest return",flush=True)
            else:print("click not accepted by narrow QA fixture",flush=True)
    print("bounded fixture deadline",flush=True)

def main():
    p=argparse.ArgumentParser()
    p.add_argument("--port",type=int,default=25580)
    p.add_argument("--command",type=pathlib.Path,required=True)
    a=p.parse_args()
    with socket.socket() as sock:
        sock.setsockopt(socket.SOL_SOCKET,socket.SO_REUSEADDR,1)
        sock.bind(("127.0.0.1",a.port));sock.listen(2);sock.settimeout(100)
        print("loopback fixture listening",flush=True)
        fixture(sock,terrain=lambda c,t,j:peer(c,t,j,a.command))
if __name__=="__main__":main()
