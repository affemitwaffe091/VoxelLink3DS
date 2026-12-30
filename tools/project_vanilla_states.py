#!/usr/bin/env python3
"""Project selected genuine state IDs from locally generated official blocks.json.
No client download, no account, no network or asset distribution.
"""
import argparse,json,pathlib,re
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('blocks',type=pathlib.Path)
p.add_argument('output',type=pathlib.Path)
p.add_argument('--protocol',type=int,required=True)
a=p.parse_args()
if not 0<a.protocol<2**31 or a.blocks.stat().st_size>64*2**20:raise SystemExit('invalid protocol or report size')
data=json.loads(a.blocks.read_text())
# Focus basic recognizable world materials. Exact identifiers, no guessed IDs.
base={'air','cave_air','void_air','grass_block','dirt','coarse_dirt','stone','cobblestone','sand','gravel','bedrock','water','lava','short_grass','fern','dandelion','poppy','snow','snow_block','clay','glass','deepslate','netherrack','mud'}
for prefix in ('oak','spruce','birch','jungle','acacia','dark_oak','mangrove','cherry','pale_oak'):
 for suffix in ('log','wood','planks','leaves','sapling'):
  base.add(prefix+'_'+suffix)
for ore in ('coal','iron','copper','gold','redstone','lapis','diamond','emerald'):
 base|={ore+'_ore','deepslate_'+ore+'_ore'}
rows=[];seen=set();safe=re.compile(r'^[a-z0-9._-]+$')
for name,block in data.items():
 if name not in {'minecraft:'+b for b in base}:continue
 for state in block['states']:
  id=state['id'];props=state.get('properties',{})
  if type(id)!=int or not 0<=id<2**31 or id in seen:raise SystemExit('invalid or duplicate state id')
  if any(not isinstance(k,str) or not isinstance(v,str) or not safe.fullmatch(k) or not safe.fullmatch(v) for k,v in props.items()):raise SystemExit('invalid state property')
  key=','.join(f'{k}={v}' for k,v in sorted(props.items())) or '-'
  if len(key)>192:raise SystemExit('state property budget')
  seen.add(id);rows.append((id,name,key))
if not rows or len(rows)>4096:raise SystemExit(f'bounded state projection refused ({len(rows)} rows)')
with a.output.open('x') as out:
 out.write(f'VMS1 {a.protocol}\n')
 for row in sorted(rows):out.write('%d %s %s\n'%row)
print('projected',len(rows),'exact state IDs (unselected states remain explicit diagnostic fallback)')
