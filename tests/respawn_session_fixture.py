#!/usr/bin/env python3
"""Same-name respawn through ordinary synthetic TCP only."""
import socket,struct,subprocess,sys,threading
from mc_fixture_779 import fixture,frame,vi,st,read_packet
def column(x):
    sections=(b'\0'*6+b'\0\1')*24
    return struct.pack('>ii',x,0)+vi(0)+vi(len(sections))+sections+vi(1)+b'\x12'+struct.pack('>h',64)+vi(7)+b'\0'+b'\0'*6
def peer(c,t,join):
    c.sendall(frame(51,join,t)+frame(47,column(0),t)+frame(74,vi(42)+struct.pack('>ddddddffi',8.5,64.,8.5,0.,0.,0.,20.,5.,0),t))
    assert read_packet(c,t)==(0,vi(42)+struct.pack('>dddff',8.5,64.,8.5,20.,5.))
    assert read_packet(c,t)==(44,b'')
    spawn=vi(0)+st('fixture:world')+vi(0)+vi(0)+b'\0\0'+vi(0)+vi(63)+b'\3'
    packed=(33<<38)|(2<<12)|64
    update=struct.pack('>Q',packed)+vi(7)+bytes.fromhex('0a0300076e65757472616c0000001700')
    c.sendall(frame(85,spawn,t)+frame(47,column(2),t)+frame(7,update,t)+frame(74,vi(43)+struct.pack('>ddddddffi',35.,64.,8.5,0.,0.,0.,15.,-5.,24),t))
    assert read_packet(c,t)==(0,vi(43)+struct.pack('>dddff',35.,64.,8.5,35.,0.))
    assert read_packet(c,t)==(44,b'')
    c.shutdown(socket.SHUT_WR)
with socket.socket() as sock:
    sock.bind(('127.0.0.1',0));sock.listen(1);sock.settimeout(8);errors=[]
    def run():
        try:fixture(sock,terrain=peer)
        except Exception as e:errors.append(e)
    t=threading.Thread(target=run,daemon=True);t.start()
    p=subprocess.run([sys.argv[1],str(sock.getsockname()[1])],timeout=12);t.join(2)
    if errors:raise errors[0]
    assert p.returncode==0 and not t.is_alive()
