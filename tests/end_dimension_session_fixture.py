#!/usr/bin/env python3
"""Neutral explicit repeated dimension transition, not actual End portal traversal."""
import socket,struct,subprocess,sys,threading
from mc_fixture_779 import fixture,frame,vi,st,read_packet
def column(x,index):
    end=index%2;sections=(b'\0'*6+b'\0'+vi(index+1))*(16 if end else 24)
    light=b'\1\2\1\2\0\0'+vi(1)+vi(2048)+bytes([0 if end else 255])*2048+vi(1)+vi(2048)+bytes([(index+1)*17])*2048
    return struct.pack('>ii',x,0)+vi(0)+vi(len(sections))+sections+b'\0'+light
def peer(c,t,join):
    c.sendall(frame(51,join,t))
    for index in range(5):
        end=index%2;x=2*index
        if index:
            respawn=vi(end)+st('fixture:end' if end else 'fixture:world')+vi(0)+vi(0)+b'\0\0'+vi(0)+vi(63)+b'\3'
            c.sendall(frame(85,respawn,t))
        pos=(x*16+.5,64.,.5);tele=vi(42+index)+struct.pack('>ddddddffi',*pos,0.,0.,0.,0.,0.,0)
        c.sendall(frame(47,column(x,index),t)+frame(74,tele,t))
        assert read_packet(c,t)==(0,vi(42+index)+struct.pack('>dddff',*pos,0.,0.))
        assert read_packet(c,t)==(44,b'')
    c.shutdown(socket.SHUT_WR)
with socket.socket() as sock:
    sock.bind(('127.0.0.1',0));sock.listen(1);sock.settimeout(8);errors=[]
    def run():
        try:fixture(sock,terrain=peer,extra_end=True)
        except Exception as e:errors.append(e)
    t=threading.Thread(target=run,daemon=True);t.start()
    p=subprocess.run([sys.argv[1],str(sock.getsockname()[1])],timeout=12);t.join(2)
    if errors:raise errors[0]
    assert p.returncode==0 and not t.is_alive()
