#!/usr/bin/env python3
"""Private owner-local 32px flow animation frames reduced to 16px nearest."""
import argparse,json,os,struct,zipfile
from pathlib import Path
from owner_png_rgba import png
p=argparse.ArgumentParser()
p.add_argument('client',type=Path);p.add_argument('output',type=Path);p.add_argument('--protocol',type=int,required=True);p.add_argument('--authorized',action='store_true',required=True)
a=p.parse_args()
if a.protocol!=779 or a.client.stat().st_size>64<<20:raise ValueError('input bound')
z=zipfile.ZipFile(a.client)
def read(n):
 i=z.getinfo(n)
 if i.file_size>1<<20:raise ValueError('texture bound')
 return z.read(i)
blob=bytearray(b'VFF1'+struct.pack('<IB',a.protocol,2))
for name in ('water_flow','lava_flow'):
 path='assets/minecraft/textures/block/'+name+'.png';w,h,src=png(read(path),True,1024)
 if w!=32 or h%32 or not 1<=h//32<=64:raise ValueError('flow dimensions')
 n=h//32;meta=json.loads(read(path+'.mcmeta'))['animation']
 if meta.get('interpolate',False):raise ValueError('interpolation unsupported')
 dur=meta.get('frametime',1);frames=meta.get('frames',list(range(n)))
 if type(dur)!=int or not 1<=dur<=1200 or not 1<=len(frames)<=128:raise ValueError('schedule bounds')
 seq=[]
 for f in frames:
  ix,dt=(f,dur) if type(f)==int else (f['index'],f.get('time',dur))
  if type(ix)!=int or type(dt)!=int or not 0<=ix<n or not 1<=dt<=1200:raise ValueError('frame')
  seq.append((ix,dt))
 blob+=struct.pack('<BB',n,len(seq))
 for ix,dt in seq:blob+=struct.pack('<BH',ix,dt)
 for i in range(n):
  blob+=bytes(src[((i*32+2*y+1)*w+2*x+1)*4+c] for y in range(16) for x in range(16) for c in range(4))
 print(name,'cells',n,'steps',len(seq),'ticks',sum(t for _,t in seq))
with os.fdopen(os.open(a.output,os.O_WRONLY|os.O_CREAT|os.O_EXCL,0o600),'wb') as f:f.write(blob)
