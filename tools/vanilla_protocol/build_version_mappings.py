#!/usr/bin/env python3
"""Generate compact factual ID mappings from two official server --reports.
No assets, bytecode, protected source, or arbitrary fallback IDs copied.
Wire packet mapping says nothing about layout compatibility; adapters must
separately qualify payload semantics. Unknown IDs are intentionally absent.
"""
import argparse,json,pathlib
p=argparse.ArgumentParser()
p.add_argument('--protocol',type=int,choices=(767,774,777),default=777)
p.add_argument('older',type=pathlib.Path);p.add_argument('canonical',type=pathlib.Path);p.add_argument('output',type=pathlib.Path)
args=p.parse_args()
def load(path,name):return json.loads((path/(name+'.json')).read_bytes())
def ranges(rows):
 out=[]
 for x,y in sorted(rows):
  if out and out[-1][0]+out[-1][2]==x and out[-1][1]+out[-1][2]==y:out[-1][2]+=1
  else:out.append([x,y,1])
 return out
def render(name,rows):
 r=ranges(rows)
 return 'inline constexpr MappingRun '+name+'[] = {\n'+''.join('    {'+','.join(map(str,row))+'},\n' for row in r)+'};\n'
def states(d):
 return {(name,tuple(sorted(v.get('properties',{}).items()))):v['id'] for name,blk in d.items() for v in blk['states']}
a,b=states(load(args.older,'blocks')),states(load(args.canonical,'blocks'))
# 26.4 introduced playlist_mode. In 26.3 the jukebox only plays a
# single record, corresponding to playlist_mode=false. Explicit semantic
# translation; not a guessed generic property fallback.
for k,v in a.items():
 if k not in b and k[0]=='minecraft:jukebox':
  target=(k[0],tuple(sorted(k[1]+(('playlist_mode','false'),))))
  if target in b:b[k]=b[target]
# Chain was renamed iron_chain; axis and waterlogged permutations unchanged.
if args.protocol==767:
 for k in a:
  if k[0]=='minecraft:chain':
   target=('minecraft:iron_chain',k[1])
   if target in b:b[k]=b[target]
result=['// Generated factual protocol %d -> native 779 ID mappings. See tools/vanilla_protocol/build_version_mappings.py.\n#pragma once\n#include "version_mapping.hpp"\nnamespace mc::mapping%d {\n'%(args.protocol,args.protocol)]
result.append(render('block_state',[(v,b[k]) for k,v in a.items() if k in b]))
a,b=load(args.older,'registries'),load(args.canonical,'registries')
for name in ['block','item','entity_type','data_component_type','mob_effect','attribute','menu','particle_type','sound_event','command_argument_type','command_suggestion_type','block_entity_type','game_event','recipe_serializer','recipe_type','enchantment_effect_component_type','stat_type','fluid','villager_type','villager_profession']:
 k='minecraft:'+name
 if k not in a or k not in b:continue
 x=a[k]['entries'];y=dict(b[k]['entries'])
 if args.protocol==767 and name in ('block','item') and 'minecraft:iron_chain' in y:y['minecraft:chain']=y['minecraft:iron_chain']
 if args.protocol==767 and name=='attribute':
  # 1.21.2 removed the historical generic/player/zombie prefixes.
  for old in x:
   if '.' in old:
    new='minecraft:'+old.split('.',1)[1]
    if new in y:y[old]=y[new]
 result.append(render(name,[(v['protocol_id'],y[k]['protocol_id']) for k,v in x.items() if k in y]))
a,b=load(args.older,'packets'),load(args.canonical,'packets')
for phase in ('configuration','play'):
 for flow in ('clientbound','serverbound'):
  x=a[phase][flow];y=b[phase][flow]
  rows=[(v['protocol_id'],y[k]['protocol_id']) for k,v in x.items() if k in y]
  # Exact legacy swing carries explicit hand. Encoder emits main-hand only for
  # modern punch events and never serializes modern attack to this ID.
  if args.protocol in (767,774) and phase=='play' and flow=='serverbound':rows.append((x['minecraft:swing']['protocol_id'],y['minecraft:punch']['protocol_id']))
  if args.protocol==767 and phase=='play' and flow=='clientbound':
   # Explicit historical packet identities, with dedicated version codecs.
   # Unmapped semantic packets use reserved internal IDs, not a modern layout.
   for old,internal in [('set_carried_item',108),('horse_screen_open',200),('add_experience_orb',201),('recipe',202)]:
    rows.append((x['minecraft:'+old]['protocol_id'],internal))
  if args.protocol==767 and phase=='play' and flow=='serverbound':
   for old,internal in [('debug_sample_subscription',200),('pick_item',201)]:
    rows.append((x['minecraft:'+old]['protocol_id'],internal))
  result.append(render(phase+'_'+flow,rows))
result.append('}\n')
args.output.write_text(''.join(result))
