#!/usr/bin/env python3
"""Independent exact owner-local image oracle and neutral replacement pack."""
import hashlib,json,pathlib,zipfile,struct,sys,zlib
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]/"tools"))
from owner_png_rgba import png
jar,registry,root=map(pathlib.Path,sys.argv[1:]);root.mkdir(parents=True,exist_ok=True)
with jar.open('rb') as f:assert hashlib.file_digest(f,'sha1').hexdigest()=='c51ee711a01fe08367403248f57ab6be85b372ac'
raw=registry.read_bytes();assert hashlib.sha256(raw).hexdigest()=='de18f1950162ddd3546d9d0e1b6adf9160b471f70773b196a3a632c7ed88c8d3'
rows=sorted((r['protocol_id'],k) for k,r in json.loads(raw)['minecraft:mob_effect']['entries'].items());assert len(rows)==41 and [i for i,k in rows]==list(range(41))
result=bytearray(b'VME1'+struct.pack('<IH',779,len(rows)))
with zipfile.ZipFile(jar) as z:
 for i,k in rows:
  source=z.read('assets/minecraft/textures/mob_effect/'+k.split(':',1)[1]+'.png');w,h,pixels=png(source,True);assert (w,h)==(18,18);result.extend(struct.pack('<H',i));result.extend(pixels)
(root/'owner-oracle.vme').write_bytes(result);print('Independent exact owner effect sprites',len(rows),len(result),hashlib.sha256(result).hexdigest())
def chunk(tag,data):return struct.pack('>I',len(data))+tag+data+struct.pack('>I',zlib.crc32(tag+data)&0xffffffff)
replacement=b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',36,36,8,6,0,0,0))+chunk(b'IDAT',zlib.compress((b'\0'+bytes((19,180,70,230))*36)*36))+chunk(b'IEND',b'')
path='assets/minecraft/textures/mob_effect/speed.png'
for name,animated in [('override.zip',False),('animated.zip',True)]:
 with zipfile.ZipFile(root/name,'w',zipfile.ZIP_DEFLATED) as z:
  z.writestr('pack.mcmeta',json.dumps({'pack':{'description':'Neutral independently created fixture','pack_format':104}}));z.writestr(path,replacement);
  if animated:z.writestr(path+'.mcmeta','{"animation":{}}')
