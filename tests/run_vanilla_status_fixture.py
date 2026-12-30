#!/usr/bin/env python3
"""Independent neutral status-only TCP test, no Mojang game server or login."""
from mc_fixture_779 import read_packet, vi, st, frame, send_frag
import socket, subprocess, sys, struct
with socket.socket() as s:
    s.bind(("127.0.0.1",0)); s.listen(1); s.settimeout(4)
    port=s.getsockname()[1]
    p=subprocess.Popen([sys.argv[1],str(port)])
    try:
        with s.accept()[0] as c:
            c.settimeout(4)
            assert read_packet(c)==(0,vi(779)+st("127.0.0.1")+struct.pack(">H",port)+vi(1))
            assert read_packet(c)==(0,b"")
            send_frag(c,frame(0,st('{"version":{"name":"Neutral status only","protocol":779},"players":{"max":1,"online":0},"description":{"text":"Neutral test"}}')))
            assert c.recv(1)==b"" # no login, no additional data
        assert p.wait(timeout=6)==0
        s.settimeout(.2)
        try:
            s.accept()
        except socket.timeout: pass
        else: raise AssertionError("unexpected second connection")
    finally:
        if p.poll() is None: p.terminate();p.wait(timeout=2)
print("Status-only TCP qualification PASS (neutral fixture, no login)")
