#!/usr/bin/env python3
"""Independent neutral selected synthetic chat, never a public account or real server."""
import sys,socket,struct,threading,subprocess
from mc_fixture_779 import fixture,frame,vi,st,read_packet
def peer(c,t,join):
    sections=(b'\0'*6+b'\0\1')*24
    column=struct.pack('>ii',0,0)+vi(0)+vi(len(sections))+sections+b'\0'+b'\0'*6
    c.sendall(frame(51,join,t)+frame(47,column,t)+frame(74,vi(42)+struct.pack('>ddddddffi',1.,64.,1.,0.,0.,0.,0.,0.,0),t))
    assert read_packet(c,t)==(0,vi(42)+struct.pack('>dddff',1.,64.,1.,0.,0.))
    assert read_packet(c,t)==(44,b'')
    expected=st('hello fixture')+struct.pack('>QQ',123456789,42)+bytes([0,0,0,0,0,1])
    assert read_packet(c,t)==(9,expected)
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
