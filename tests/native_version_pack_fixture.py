import struct,zlib,zipfile,sys
def chunk(tag,b):return struct.pack('>I',len(b))+tag+b+struct.pack('>I',zlib.crc32(tag+b)&0xffffffff)
png=b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',16,16,8,6,0,0,0))+chunk(b'IDAT',zlib.compress((b'\0'+bytes([74,166,91,255])*16)*16))+chunk(b'IEND',b'')
with zipfile.ZipFile(sys.argv[1],'w',zipfile.ZIP_DEFLATED) as z:
 z.writestr('pack.mcmeta','{"pack":{"description":"Original neutral green fixture","pack_format":1}}')
 z.writestr('assets/minecraft/textures/block/stone.png',png)
