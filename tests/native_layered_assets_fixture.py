import struct,zlib,zipfile,sys,json
from pathlib import Path
root=Path(sys.argv[1])
def chunk(tag,b):return struct.pack('>I',len(b))+tag+b+struct.pack('>I',zlib.crc32(tag+b)&0xffffffff)
def png(rgba):return b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',16,16,8,6,0,0,0))+chunk(b'IDAT',zlib.compress((b'\0'+bytes(rgba)*16)*16))+chunk(b'IEND',b'')
def pack(name,color,model=False,bad=False):
    with zipfile.ZipFile(root/name,'w',zipfile.ZIP_DEFLATED) as z:
        z.writestr('pack.mcmeta','{"pack":{"description":"Original neutral layered fixture"}}')
        z.writestr('assets/minecraft/textures/block/stone.png',png(color))
        if model:
            e={"from":[0,0,0],"to":[16,8,16],"faces":{f:{"texture":"#all","uv":[0,0,16,16]} for f in ["north","south","west","east","up","down"]}}
            z.writestr('assets/minecraft/models/block/stone.json',json.dumps({"textures":{"all":"minecraft:block/stone"},"elements":[e]}))
        if bad:
            z.writestr('assets/minecraft/blockstates/stone.json','{"variants":{"":{"model":"minecraft:block/nonexistent"}}}')
pack('low.zip',[150,10,20,255],True)
pack('high.zip',[20,220,30,255])
pack('bad.zip',[20,220,30,255],False,True)
