#!/usr/bin/env python3
"""Independent neutral socket lifecycle around official neutral sound codec witnesses."""
import sys,socket,struct,threading,subprocess
from mc_fixture_779 import fixture,frame,vi,read_packet
def peer(c,t,join):
    sections=(b'\0'*6+b'\0\1')*24
    column=struct.pack('>ii',0,0)+vi(0)+vi(len(sections))+sections+b'\0'+b'\0'*6
    c.sendall(frame(51,join,t)+frame(47,column,t)+frame(74,vi(42)+struct.pack('>ddddddffi',1.,64.,1.,0.,0.,0.,0.,0.,0),t))
    assert read_packet(c,t)==(0,vi(42)+struct.pack('>dddff',1.,64.,1.,0.,0.))
    assert read_packet(c,t)==(44,b'')
    fixed=bytes.fromhex('000b666978747572653a746170014100000004fffffff600000014ffffffe23f0000003fa00000000000000000002a')
    entity=bytes.fromhex('000b666978747572653a746170014100000004ac023f0000003fa00000000000000000002a')
    stop=bytes.fromhex('03040b666978747572653a746170')
    c.sendall(frame(120,fixed,t)+frame(120,fixed[:-1],t)+frame(119,entity,t)+frame(122,stop,t))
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
