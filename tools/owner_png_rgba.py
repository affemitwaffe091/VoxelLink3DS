"""Bounded original VoxelLink owner texture decoder (shared projector algorithm)."""
import struct,zlib
class Unsupported(Exception):pass
def png(data,generic=False,max_height=256):
 if data[:8]!=b'\x89PNG\r\n\x1a\n':raise Unsupported('PNG signature')
 pos=8;chunks={};compressed=[]
 while pos+12<=len(data):
  n=struct.unpack_from('>I',data,pos)[0];tag=data[pos+4:pos+8];b=data[pos+8:pos+8+n]
  if pos+12+n>len(data) or zlib.crc32(tag+b)!=struct.unpack_from('>I',data,pos+8+n)[0]:raise Unsupported('PNG CRC')
  pos+=n+12
  if tag==b'IDAT':compressed.append(b)
  else:chunks[tag]=b
  if tag==b'IEND':break
 w,h,depth,t,comp,filt,inter=struct.unpack('>2I5B',chunks[b'IHDR'])
 if comp or filt or inter or (not generic and (w!=16 or h%16 or not 1<=h//16<=64)) or (generic and (not 1<=w<=256 or not 1<=h<=min(1024,max_height))):raise Unsupported('texture dimensions or format')
 nc={0:1,2:3,3:1,4:2,6:4}.get(t,0)
 if not nc or depth not in (1,2,4,8) or (depth!=8 and t not in (0,3)):raise Unsupported('PNG format')
 stride=(w*nc*depth+7)//8;bpp=max(1,(nc*depth+7)//8)
 dec=zlib.decompressobj();raw=dec.decompress(b''.join(compressed),(stride+1)*h+1)
 if len(raw)!=(stride+1)*h or not dec.eof or dec.unused_data or dec.unconsumed_tail:raise Unsupported('PNG size')
 prev=[0]*stride;out=bytearray();pal=chunks.get(b'PLTE',b'');tr=chunks.get(b'tRNS',b'')
 for y in range(h):
  row=list(raw[y*(stride+1)+1:(y+1)*(stride+1)]);f=raw[y*(stride+1)]
  if f>4:raise Unsupported('PNG filter')
  for i in range(stride):
   x=row[i-bpp] if i>=bpp else 0;v=prev[i];q=prev[i-bpp] if i>=bpp else 0
   pred=x+v-q;pa,pb,pc=abs(pred-x),abs(pred-v),abs(pred-q)
   row[i]=(row[i]+(0,x,v,(x+v)//2,x if pa<=pb and pa<=pc else v if pb<=pc else q)[f])&255
  prev=row
  for x in range(w):
   if depth<8:
    v=(row[x*depth//8]>>(8-depth-(x*depth)%8))&((1<<depth)-1)
    px=[v]
   else:px=row[x*nc:(x+1)*nc]
   if t==3:
    i=px[0];rgb=pal[i*3:i*3+3]
    if len(rgb)!=3:raise Unsupported('palette')
    out+=rgb+bytes([tr[i] if i<len(tr) else 255])
   elif t==6:out+=bytes(px)
   elif t==2:out+=bytes(px+[0 if len(tr)==6 and tuple(px)==struct.unpack('>3H',tr) else 255])
   elif t==4:out+=bytes([px[0]]*3+[px[1]])
   else:
    v=px[0]*255//((1<<depth)-1);out+=bytes([v,v,v,0 if len(tr)==2 and px[0]==struct.unpack('>H',tr)[0] else 255])
 return (w,h,bytes(out)) if generic else (h//16,bytes(out))
