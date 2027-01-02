import zipfile,zlib,struct,sys,subprocess,tempfile,pathlib
def png(rgba):
    def chunk(t,v):return struct.pack('>I',len(v))+t+v+struct.pack('>I',zlib.crc32(t+v))
    return b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',16,16,8,6,0,0,0))+chunk(b'IDAT',zlib.compress((b'\0'+bytes(rgba)*16)*16))+chunk(b'IEND',b'')
with tempfile.TemporaryDirectory() as d:
    p=pathlib.Path(d)
    with zipfile.ZipFile(p/'valid.zip','w',zipfile.ZIP_DEFLATED) as z:
        z.writestr('pack.mcmeta','{"pack":{"description":"Neutral","pack_format":1}}')
        for n in ('stone','dirt','glass'):z.writestr('assets/minecraft/textures/block/'+n+'.png',png([44,100,230,255]))
        z.writestr('assets/minecraft/models/block/unused.json','{}')
    (p/'invalid.vft').write_bytes(b'wrong')
    with zipfile.ZipFile(p/'invalid.zip','w') as z:
        z.writestr('pack.mcmeta','{}')
        z.writestr('../outside','no')
    subprocess.check_call([sys.argv[1],sys.argv[2],str(p/'valid.zip'),str(p/'invalid.vft'),str(p/'invalid.zip'),*sys.argv[3:]])
