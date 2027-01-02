#!/usr/bin/env python3
"""Independent owner-local palette-indexed armor trim projection; no assets in Git."""
import argparse,struct,zipfile
from pathlib import Path
from owner_png_rgba import png
p=argparse.ArgumentParser();p.add_argument('client',type=Path);p.add_argument('output',type=Path);p.add_argument('--authorized',required=True,action='store_true');a=p.parse_args()
if a.client.stat().st_size>64<<20:raise ValueError('input bound')
patterns='bolt coast dune eye flow host raiser rib sentry shaper silence snout spire tide vex ward wayfinder wild'.split()
palettes='amethyst copper copper_darker diamond diamond_darker emerald gold gold_darker iron iron_darker lapis netherite netherite_darker quartz redstone resin'.split()
with zipfile.ZipFile(a.client) as z:
 def image(path,w,h):
  i=z.getinfo('assets/minecraft/textures/'+path+'.png');assert i.file_size<=1<<20
  x,y,data=png(z.read(i),True);assert (x,y)==(w,h);return data
 base=image('palettes/trim_base',8,1);colors={bytes(base[i:i+4]):i//4+1 for i in range(0,32,4)};assert len(colors)==8 and all(c[3]==255 for c in colors)
 out=bytearray(b'VTR1'+struct.pack('<IBB',779,len(patterns),len(palettes)))
 for pattern in patterns:
  out+=bytes([len(pattern)])+pattern.encode()
  for layer in ('humanoid','humanoid_leggings'):
   data=image('trims/entity/'+layer+'/'+pattern,64,32);out+=bytes(0 if not data[i+3] else colors[bytes(data[i:i+4])] for i in range(0,len(data),4))
 for palette in palettes:
  data=image('palettes/trim/'+palette,8,1);assert all(data[i]==255 for i in range(3,32,4));out+=bytes([len(palette)])+palette.encode()+data
 a.output.write_bytes(out);print(len(patterns),len(palettes),len(out))
