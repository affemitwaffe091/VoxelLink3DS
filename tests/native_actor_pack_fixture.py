import pathlib,struct,zlib,zipfile,sys
root=pathlib.Path(sys.argv[1]);root.mkdir(parents=True,exist_ok=True)
def png(w,h,color):
 def chunk(t,b):return struct.pack('>I',len(b))+t+b+struct.pack('>I',zlib.crc32(t+b))
 return b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',w,h,8,6,0,0,0))+chunk(b'IDAT',zlib.compress((b'\0'+bytes(color)*w)*h))+chunk(b'IEND',b'')
for name,w,h,color in [('low.zip',64,32,(225,19,17,255)),('high.zip',64,32,(19,225,17,255)),('bad.zip',32,32,(17,19,225,255))]:
 with zipfile.ZipFile(root/name,'w',zipfile.ZIP_DEFLATED) as z:
  z.writestr('pack.mcmeta','{"pack":{"description":"Neutral independent equipment layer"}}');z.writestr('assets/minecraft/textures/entity/equipment/humanoid/leather.png',png(w,h,color))
