#!/usr/bin/env python3
"""Independent static cube model projection over a permitted local resource pack.
Uses exact loaded block-state report IDs, never vanilla proprietary assets.
Does not interpret arbitrary rotated/multipart model assets.
"""
import argparse,json,pathlib,re,struct,zipfile
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('local_archive',type=pathlib.Path)
p.add_argument('state_projection',type=pathlib.Path)
p.add_argument('new_output_zip',type=pathlib.Path)
p.add_argument('--authorized',action='store_true',required=True)
a=p.parse_args()
if a.local_archive.stat().st_size>256*2**20 or a.state_projection.stat().st_size>2*2**20:raise SystemExit('size bounds')
faces=('west','east','down','up','north','south')
rows=a.state_projection.read_text().splitlines()
if len(rows)>4097 or not rows or not rows[0].startswith('VMS1 '):raise SystemExit('bad projection')
byblock={}
for row in rows[1:]:
 ident,block,props=row.split()
 if not re.fullmatch(r'minecraft:[a-z0-9_]+',block):raise SystemExit('invalid block')
 byblock.setdefault(block.split(':')[1],[]).append(props)
with zipfile.ZipFile(a.local_archive) as z,zipfile.ZipFile(a.new_output_zip,'x',compression=zipfile.ZIP_DEFLATED) as out:
 names={}
 for info in z.infolist():
  n=info.filename
  i=n.find('assets/minecraft/textures/block/')
  if i>=0:
   name=n[i:]
   if name in names:raise SystemExit('duplicate texture path')
   names[name]=info
 written=set();mapped=0;blocks=0
 def texture(name):
  src='assets/minecraft/textures/block/'+name+'.png';info=names.get(src)
  if not info or info.file_size>65536:return None
  with z.open(info) as f:d=f.read(65537)
  if len(d)!=info.file_size or len(d)<24 or d[:8]!=b'\x89PNG\r\n\x1a\n' or struct.unpack('>II',d[16:24])!=(16,16):return None
  return src,d
 for block,states in byblock.items():
  if block in ('air','cave_air','void_air','water','lava','short_grass','fern','dandelion','poppy','snow') or block.endswith('_sapling'):continue
  # Only known full cubes from selected report. Partial blocks deliberately
  # remain diagnostic until original model or verified geometry is available.
  variants={}
  for n,props in enumerate(states):
   tex=[block]*6
   if block=='grass_block':
    tex=['grass_block_side']*6;tex[2]='dirt';tex[3]='grass_block_top'
    if 'snowy=true' in props:
     for i in (0,1,4,5):tex[i]='grass_block_snow'
   elif block.endswith('_log'):
    axis=next((x[-1] for x in props.split(',') if x.startswith('axis=')),None)
    if axis not in ('x','y','z'):continue
    ix='xyz'.index(axis)*2;tex[ix]=tex[ix+1]=block+'_top'
   elif block.endswith('_wood'):
    tex=[block.removesuffix('_wood')+'_log']*6
   textures=[texture(t) for t in tex]
   if any(t is None for t in textures):continue
   model=f'block/vl3ds/{block}/{n}'
   model_json={'elements':[{'from':[0,0,0],'to':[16,16,16],'faces':{f:{'texture':'minecraft:block/'+t,'cullface':f} for f,t in zip(faces,tex)}}]}
   out.writestr('assets/minecraft/models/'+model+'.json',json.dumps(model_json,separators=(',',':')))
   variants['' if props=='-' else props]={'model':'minecraft:'+model}
   for src,d in textures:
    if src not in written:out.writestr(src,d);written.add(src)
   mapped+=1
  if variants:
   out.writestr(f'assets/minecraft/blockstates/{block}.json',json.dumps({'variants':variants},separators=(',',':')));blocks+=1
print(f'projected independent static cube models for {mapped} exact states / {blocks} blocks, {len(written)} actual 16x16 source textures; others fallback')
