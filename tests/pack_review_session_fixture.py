#!/usr/bin/env python3
"""Independent neutral ordinary localhost server lifecycle; no remote pack URL fetch."""
import sys,socket,struct,threading,subprocess
from mc_fixture_779 import fixture,frame,vi,st,read_packet
def offer(n,required):
    return b'\0'*15+bytes([n])+st('https://example.invalid/pack.zip')+st('a'*40)+bytes([required,0])
def peer(c,t,join):
    sections=(b'\0'*6+b'\0\1')*24
    column=struct.pack('>ii',0,0)+vi(0)+vi(len(sections))+sections+b'\0'+b'\0'*6
    c.sendall(frame(51,join,t)+frame(47,column,t)+frame(74,vi(42)+struct.pack('>ddddddffi',1.,64.,1.,0.,0.,0.,0.,0.,0),t))
    assert read_packet(c,t)==(0,vi(42)+struct.pack('>dddff',1.,64.,1.,0.,0.))
    assert read_packet(c,t)==(44,b'')
    c.sendall(frame(83,offer(1,False),t))
    assert read_packet(c,t)==(50,b'\0'*15+b'\1\1')
    keepalive=struct.pack('>q',123)
    c.sendall(frame(46,keepalive,t))
    assert read_packet(c,t)==(28,keepalive)
    c.sendall(frame(83,offer(2,True),t))
    assert read_packet(c,t)==(50,b'\0'*15+b'\2\1')
    c.sendall(frame(33,b'',t));c.shutdown(socket.SHUT_WR)
with socket.socket() as sock:
    sock.bind(('127.0.0.1',0));sock.listen(1);sock.settimeout(8);errors=[]
    def run():
        try:fixture(sock,terrain=peer)
        except Exception as e:errors.append(e)
    t=threading.Thread(target=run,daemon=True);t.start()
    p=subprocess.run([sys.argv[1],str(sock.getsockname()[1])],timeout=12);t.join(2)
    if errors:raise errors[0]
    assert p.returncode==0 and not t.is_alive()
