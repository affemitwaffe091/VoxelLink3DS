#!/usr/bin/env python3
# Original geometric art, no Minecraft artwork or audio.
from pathlib import Path
import struct, zlib, wave

def png(path,w,h):
    out=bytearray()
    for y in range(h):
        out.append(0)
        for x in range(w):
            X=(x+.5)/w; Y=(y+.5)/h
            c=(17,28,43)
            if .28<X<.72 and .24<Y<.66:
                c=(69,182,154) if Y<.38 else ((38,108,124) if X<.5 else (30,81,105))
            if .40<X<.60 and .70<Y<.80: c=(246,180,69)
            out.extend(c)
    def chunk(t,v): return struct.pack('!I',len(v))+t+v+struct.pack('!I',zlib.crc32(t+v)&0xffffffff)
    path.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('!2I5B',w,h,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(out,9))+chunk(b'IEND',b''))
png(Path('packaging/icon.png'),48,48)
png(Path('packaging/banner.png'),256,128)
with wave.open('packaging/silent.wav','wb') as f:
    f.setparams((1,2,22050,2205,'NONE','not compressed'));f.writeframes(bytes(4410))
