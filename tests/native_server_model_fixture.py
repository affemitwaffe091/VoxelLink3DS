#!/usr/bin/env python3
"""Neutral independently created model/texture fixtures; no remote requests."""
import pathlib,struct,zlib,zipfile,json,sys
root=pathlib.Path(sys.argv[1]);root.mkdir(parents=True,exist_ok=True)
def chunk(tag,data):return struct.pack('>I',len(data))+tag+data+struct.pack('>I',zlib.crc32(tag+data)&0xffffffff)
def png(c):return b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',16,16,8,6,0,0,0))+chunk(b'IDAT',zlib.compress((b'\0'+bytes(c)*16)*16))+chunk(b'IEND',b'')
def model(h):return {'textures':{'all':'minecraft:block/stone'},'elements':[{'from':[0,0,0],'to':[16,h,16],'faces':{f:{'texture':'#all','uv':[0,0,16,16]} for f in ('north','south','west','east','up','down')}}]}
def pack(name,color=None,height=None,extra=None,format=104):
 with zipfile.ZipFile(root/name,'w',zipfile.ZIP_DEFLATED) as z:
  z.writestr('pack.mcmeta',json.dumps({'pack':{'description':'Neutral independently created fixture','pack_format':format}}))
  if color:z.writestr('assets/minecraft/textures/block/stone.png',png(color))
  if height:z.writestr('assets/minecraft/models/block/stone.json',json.dumps(model(height)))
  if extra:z.writestr(extra[0],json.dumps(extra[1]))
pack('local.zip',[150,10,20,255],8)
pack('server.zip',[20,220,30,255],4)
pack('upper.zip',[40,50,230,255])
pack('unknown.zip',extra=('assets/minecraft/font/extra.json',{'providers':[]}))
pack('unused.zip',extra=('assets/demo/models/block/unused.json',model(12)))
pack('invalid-format.zip',[20,220,30,255],4,format=50)
pack('invalid-model.zip',extra=('assets/minecraft/blockstates/stone.json',{'variants':{'':{'model':'minecraft:block/does_not_exist'}}}))
