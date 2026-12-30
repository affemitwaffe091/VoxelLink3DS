#!/usr/bin/env python3
"""Independent generated Euler projection fixture; no Minecraft art."""
import tempfile,pathlib,subprocess,struct,json,zipfile,zlib,sys
def png_chunk(tag,data):
 return struct.pack('>I',len(data))+tag+data+struct.pack('>I',zlib.crc32(tag+data))
png=b'\x89PNG\r\n\x1a\n'+png_chunk(b'IHDR',struct.pack('>2I5B',16,16,8,6,0,0,0))+png_chunk(b'IDAT',zlib.compress((b'\0'+bytes([255,0,0,255])*16)*16))+png_chunk(b'IEND',b'')
with tempfile.TemporaryDirectory() as t:
 p=pathlib.Path(t)
 with zipfile.ZipFile(p/'fixture.zip','w') as archive:
  archive.writestr('assets/minecraft/textures/block/test.png',png)
  archive.writestr('assets/minecraft/blockstates/test.json',json.dumps({'variants':{'':{'model':'minecraft:block/test'}}}))
  archive.writestr('assets/minecraft/models/block/test.json',json.dumps({'elements':[{'from':[0,0,0],'to':[16,16,16],'rotation':{'origin':[8,8,8],'x':90,'y':90,'z':0},'faces':{'up':{'texture':'minecraft:block/test'}}}]}))
 (p/'blocks.json').write_text(json.dumps({'minecraft:air':{'states':[{'id':0}]},'minecraft:test':{'states':[{'id':1}]}}))
 script=pathlib.Path(__file__).resolve().parents[1]/'tools/project_full_vanilla.py'
 subprocess.run([sys.executable,str(script),str(p/'fixture.zip'),str(p/'blocks.json'),str(p/'out'), '--protocol','779','--authorized'],check=True)
 b=(p/'out').read_bytes();assert b[:4]==b'VFT4'
 assert struct.unpack_from('<4I',b,4)==(779,2,3,2)
 assert struct.unpack_from('<2H',b,20)==(1,2)
 at=20+4+4
 assert b[at:at+2]==bytes((1,1))
 at+=2
 assert struct.unpack_from('<6h2B',b,at)==(0,0,0,256,256,256,1,1)
 at+=14+6*14+3*24
 # Original +Y face point order is Z then X. Independently evaluate X90,
 # then Y90 about center: (x,y,z)->(y,-z,-x) in centered coordinates.
 assert struct.unpack_from('<12h',b,at)==(256,256,256,256,0,256,256,0,0,256,256,0)
print('generated X/Y Euler face order and quarter-turn coordinate oracle PASS')
