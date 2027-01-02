#!/usr/bin/env python3
"""Project only reviewed exact vanilla state-name families for optional VTK1.
Run locally on same-version official server-generated blocks.json; no art.
An unknown family is not assigned a biome rule by numeric state ID.
"""
import argparse,json,struct
from pathlib import Path
p=argparse.ArgumentParser()
p.add_argument('blocks',type=Path)
p.add_argument('output',type=Path)
p.add_argument('--protocol',type=int,required=True)
a=p.parse_args()
if a.protocol != 779: raise SystemExit('unreviewed protocol')
families={
  1: {'grass_block','short_grass','tall_grass','fern','large_fern','pink_petals','wildflowers'},
  2: {'water'},
  3: {'oak_leaves','jungle_leaves','acacia_leaves','dark_oak_leaves','mangrove_leaves','vine'},
  4: {'leaf_litter'}
}
data=json.loads(a.blocks.read_text()); rows={}
for name,block in data.items():
    kind=next((k for k,names in families.items() if name.startswith('minecraft:') and name[10:] in names),0)
    for state in block['states']:
        i=state['id']
        if type(i) is not int or not 0<=i<65536 or i in rows: raise ValueError('state IDs')
        rows[i]=kind
if not rows or len(rows)!=max(rows)+1: raise ValueError('state coverage')
a.output.write_bytes(b'VTK1'+struct.pack('<II',a.protocol,len(rows))+bytes(rows[i] for i in range(len(rows))))
print('states',len(rows),'reviewed family rows',sum(bool(k) for k in rows.values()))
