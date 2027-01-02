#!/usr/bin/env python3
"""Owner-local painting dimensions and exact texels; metadata recipe only in Git."""
import argparse,json,struct,zipfile
from pathlib import Path
from owner_png_rgba import png
p=argparse.ArgumentParser();p.add_argument('client',type=Path);p.add_argument('output',type=Path);p.add_argument('--metadata-recipe',type=Path);p.add_argument('--authorized',required=True,action='store_true');a=p.parse_args()
if a.client.stat().st_size>64<<20:raise ValueError('input bound')
with zipfile.ZipFile(a.client) as z:
 rows=[]
 for n in z.namelist():
  if n.startswith('data/minecraft/painting_variant/') and n.endswith('.json'):
   x=json.loads(z.read(n));name=n.split('/')[-1][:-5];assert x['asset_id']=='minecraft:'+name and 1<=x['width']<=4 and 1<=x['height']<=4;rows.append((name,x['width'],x['height']))
 rows.sort();assert len(rows)<=64
 def tiles(path,w,h):
  i=z.getinfo('assets/minecraft/textures/'+path+'.png');assert i.file_size<=1<<20
  x,y,data=png(z.read(i),True);assert (x,y)==(16*w,16*h)
  for ty in range(h):
   for tx in range(w):yield bytes(data[((ty*16+yy)*x+tx*16+xx)*4+c] for yy in range(16) for xx in range(16) for c in range(4))
 count=sum(w*h for _,w,h in rows)+17;out=bytearray(b'VPA1'+struct.pack('<IBH',779,len(rows),count));first=0
 for name,w,h in rows:out+=bytes([len(name)])+name.encode()+struct.pack('<BBH',w,h,first);first+=w*h
 for name,w,h in rows:
  for tile in tiles('painting/'+name,w,h):out+=tile
 for tile in tiles('painting/back',1,1):out+=tile
 for tile in tiles('entity/experience/experience_orb',4,4):out+=tile
 a.output.write_bytes(out)
 if a.metadata_recipe:a.metadata_recipe.write_text('// Factual owner-local 26.4.1 painting variant names and dimensions; no asset pixels.\n'+''.join('{"%s",%d,%d},\n'%(n,w,h) for n,w,h in rows))
 print(len(rows),count,len(out))
