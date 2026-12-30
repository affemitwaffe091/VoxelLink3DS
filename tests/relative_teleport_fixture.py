#!/usr/bin/env python3
"""Independent neutral protocol779 absolute + relative teleport exchange."""
import socket,struct,subprocess,sys,threading
from mc_fixture_779 import fixture,frame,vi,read_packet
def peer(c,t,join):
    c.sendall(frame(51,join,t))
    c.sendall(frame(74,vi(42)+struct.pack('>ddddddffi',8.5,64.,8.5,0.,0.,0.,20.,5.,0),t))
    assert read_packet(c,t)==(0,vi(42)+struct.pack('>dddff',8.5,64.,8.5,20.,5.))
    c.sendall(frame(74,vi(43)+struct.pack('>ddddddffi',1.25,2.,-.5,0.,0.,0.,15.,-5.,31),t))
    assert read_packet(c,t)==(0,vi(43)+struct.pack('>dddff',9.75,66.,8.,35.,0.))
    c.sendall(frame(74,vi(44)+struct.pack('>ddddddffi',9.75,66.,8.,.125,.125,.25,35.,0.,0),t))
    assert read_packet(c,t)==(0,vi(44)+struct.pack('>dddff',9.75,66.,8.,35.,0.))
    c.sendall(frame(74,vi(45)+struct.pack('>ddddddffi',9.75,66.,8.,.125,-.125,-.125,35.,0.,224),t))
    assert read_packet(c,t)==(0,vi(45)+struct.pack('>dddff',9.75,66.,8.,35.,0.))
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
