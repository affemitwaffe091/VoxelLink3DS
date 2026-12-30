#!/usr/bin/env python3
"""Compare original generated atlas to installed devkitPro tex3ds bytes."""
import pathlib
import struct
import subprocess
import sys
import tempfile
import zlib

def chunk(tag, data):
    return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data))

fixture = pathlib.Path(sys.argv[1]).resolve()
tex3ds = sys.argv[2] if len(sys.argv)>2 else "/opt/devkitpro/tools/bin/tex3ds"
with tempfile.TemporaryDirectory() as d:
    p = pathlib.Path(d)
    for side in (32, 256, 512, 1024):
        subprocess.run([str(fixture), str(side), str(p/"cpu"), str(p/"gpu")], check=True)
        pixels=(p/"cpu").read_bytes()
        rows=b"".join(b"\0"+pixels[y*side*4:(y+1)*side*4] for y in range(side))
        png=(b"\x89PNG\r\n\x1a\n"+
             chunk(b"IHDR", struct.pack(">2I5B",side,side,8,6,0,0,0))+
             chunk(b"IDAT", zlib.compress(rows))+chunk(b"IEND",b""))
        (p/"in.png").write_bytes(png)
        subprocess.run([tex3ds,"-r","-f","rgba8","-z","none","-o",str(p/"ref"),str(p/"in.png")],check=True)
        reference=(p/"ref").read_bytes()
        actual=(p/"gpu").read_bytes()
        # Raw output still carries the standard four-byte none-compression header.
        assert reference[0]==0 and int.from_bytes(reference[1:4],"little")==len(actual)
        assert reference[4:]==actual, f"exact RGBA8 mismatch for side={side}"
        print(f"PASS tex3ds reference {side}x{side}: {len(actual)} bytes exact")
