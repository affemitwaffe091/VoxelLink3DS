#!/usr/bin/env python3
"""Generate original authorized 16x16 texture fixture, import and test CPU atlas."""
import pathlib
import tempfile
import struct
import zlib
import zipfile
import json
import subprocess
import sys
ROOT=pathlib.Path(__file__).resolve().parents[1]
def chunk(name,data):
    return struct.pack(">I",len(data))+name+data+struct.pack(">I",zlib.crc32(name+data))
def png16(cutout=False):
    lines=[]
    for y in range(16):
        row=bytearray([0])
        for x in range(16):
            row.extend([x*13,y*11,(x^y)*7,(255 if (x+y)%2 else 0) if cutout else 255-x*2-y*3])
        lines.append(row)
    return b"\x89PNG\r\n\x1a\n"+chunk(b"IHDR",struct.pack(">IIBBBBB",16,16,8,6,0,0,0))+chunk(
        b"IDAT",zlib.compress(b"".join(lines)))+chunk(b"IEND",b"")
with tempfile.TemporaryDirectory() as tmp:
    root=pathlib.Path(tmp)
    archive=root/"neutral.zip"
    out=root/"out"
    with zipfile.ZipFile(archive,"w",compression=zipfile.ZIP_DEFLATED) as z:
        z.writestr("assets/demo/textures/block/test.png",png16())
        z.writestr("assets/demo/textures/block/alternate.png",png16(cutout=True))
        faces={d:{"texture":"#all","cullface":d} for d in ("west","east","down","up","north","south")}
        faces["up"]={"texture":"#top","cullface":"up"}
        z.writestr("assets/demo/models/block/parent.json",json.dumps({"textures":{"all":"#side","side":"demo:block/test","top":"demo:block/alternate"},
            "elements":[{"from":[0,0,0],"to":[16,16,16],"faces":faces}]}))
        z.writestr("assets/demo/models/block/child.json",json.dumps({"parent":"demo:block/parent"}))
        z.writestr("assets/demo/models/block/unsupported.json",json.dumps({"parent":"demo:block/parent","elements":[{"from":[0,0,0],"to":[16,8,16],"faces":faces}]}))
        z.writestr("assets/demo/models/block/slab.json",json.dumps({"parent":"demo:block/parent","elements":[{"from":[0,0,0],"to":[16,8,16],"faces":{"up":{"texture":"#top","uv":[0,0,16,16]},"west":{"texture":"#all","uv":[0,8,16,16],"cullface":"west"}}}]}))
        z.writestr("assets/demo/models/block/rotated.json",json.dumps({"parent":"demo:block/slab","elements":[{"from":[0,0,0],"to":[16,8,16],"rotation":{"angle":22.5},"faces":{"up":{"texture":"#top","uv":[0,0,16,16]}}}]}))
        z.writestr("assets/demo/models/block/complex.json",json.dumps({"parent":"demo:block/parent","elements":[
            {"from":[0,0,0],"to":[16,4,16],"faces":{"up":{"texture":"#top","uv":[0,0,16,16]},"west":{"texture":"#all","uv":[0,8,16,16],"cullface":"west"}}},
            {"from":[4,4,4],"to":[12,16,12],"faces":{"north":{"texture":"#all","uv":[4,0,12,12]},"up":{"texture":"#top","uv":[4,4,12,12],"cullface":"up"}}}
        ]}))
        z.writestr("assets/demo/blockstates/complex.json",json.dumps({"variants":{"shape=base":{"model":"demo:block/complex"},"shape=rotated":{"model":"demo:block/complex","y":90}}}))
        z.writestr("assets/demo/blockstates/fixture.json",json.dumps({"variants":{"lit=true":{"model":"demo:block/child"},"lit=false":{"model":"demo:block/unsupported"}}}))
    subprocess.run([sys.executable,str(ROOT/"tools/import_mod_assets.py"),"--authorized",str(archive),str(out)],check=True)
    subprocess.run([sys.argv[1] if len(sys.argv)>1 else str(ROOT/"build/mod_texture_atlas_test"),str(out)],check=True)
