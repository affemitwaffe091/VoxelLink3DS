#!/usr/bin/env python3
"""Project owner's local ASCII glyph masks and exact same-version sign facings.
No archive extraction, no downloads, private output only.
"""
import argparse,json,os,struct,zipfile
from pathlib import Path
from owner_png_rgba import png
p=argparse.ArgumentParser()
p.add_argument('client',type=Path);p.add_argument('blocks',type=Path);p.add_argument('output',type=Path);p.add_argument('--emit-native-recipe',type=Path);p.add_argument('--protocol',type=int,required=True);p.add_argument('--authorized',action='store_true',required=True)
a=p.parse_args()
if a.protocol!=779 or a.client.stat().st_size>64<<20 or a.blocks.stat().st_size>64<<20:raise ValueError('input bound')
with zipfile.ZipFile(a.client) as z:
 def read(n):
  info=z.getinfo(n)
  if info.file_size>1<<20:raise ValueError('entry bound')
  return z.read(info)
 providers=json.loads(read('assets/minecraft/font/include/default.json'))['providers']
 provider=next(x for x in providers if x.get('file')=='minecraft:font/ascii.png')
 w,h,rgba=png(read('assets/minecraft/textures/font/ascii.png'),True)
 chars=provider['chars']
 if (w,h)!=(128,128) or len(chars)!=16 or any(len(row)!=16 for row in chars):raise ValueError('glyph layout')
 glyphs={};cells={}
 for y,row in enumerate(chars):
  for x,c in enumerate(row):
   if 32<=ord(c)<=126:
    cells[c]=y*16+x
    glyphs[c]=bytes(sum((rgba[((y*8+dy)*w+x*8+dx)*4+3]>127)<<dx for dx in range(8)) for dy in range(8))
 if len(glyphs)!=95:raise ValueError('ASCII coverage')
 report=json.loads(a.blocks.read_text());rows={}
 for name,b in report.items():
  if not name.startswith('minecraft:') or not name.endswith('_sign'):continue
  for s in b['states']:
   pr=s.get('properties',{});state=s['id']
   if 'rotation' in pr:direction=int(pr['rotation'])
   elif 'facing' in pr:direction={'south':0,'west':4,'north':8,'east':12}[pr['facing']]
   else:continue
   if not 0<state<65536 or not 0<=direction<16 or state in rows:raise ValueError('sign state')
   rows[state]=direction
 if not 0<len(rows)<=2048:raise ValueError('state count')
 if a.emit_native_recipe:
  with a.emit_native_recipe.open('w') as f:
   f.write('// Factual glyph-cell indices and exact version sign state orientations; no original font pixels.\n')
   f.write('static constexpr uint8_t sign_glyph_cells_779[]={'+','.join(str(cells[chr(c)]) for c in range(32,127))+'};\n')
   f.write('static constexpr SignState sign_states_779[]={\n')
   for state,direction in sorted(rows.items()):f.write(' {'+str(state)+','+str(direction)+'},\n')
   f.write('};\n')
 blob=b'VSG1'+struct.pack('<IH',a.protocol,len(rows))+b''.join(glyphs[chr(c)] for c in range(32,127))+b''.join(struct.pack('<HB',k,v) for k,v in sorted(rows.items()))
 with os.fdopen(os.open(a.output,os.O_WRONLY|os.O_CREAT|os.O_EXCL,0o600),'wb') as f:f.write(blob)
 print('ASCII glyph masks',len(glyphs),'exact sign state facings',len(rows),'bytes',len(blob))
