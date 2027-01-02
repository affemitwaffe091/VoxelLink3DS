#!/usr/bin/env python3
"""Exact local official report state→banner dye, no resource pixels."""
import argparse,json,struct
from pathlib import Path
from project_banner_patterns import DYES
p=argparse.ArgumentParser()
p.add_argument('blocks',type=Path);p.add_argument('output',type=Path);p.add_argument('--protocol',type=int,required=True)
p.add_argument('--facings',action='store_true')
a=p.parse_args()
if a.protocol!=779:raise ValueError('unreviewed registry version')
report=json.loads(a.blocks.read_text())
rows={}
for i,dye in enumerate(DYES):
 for kind in ('_banner','_wall_banner'):
  for s in report['minecraft:'+dye+kind]['states']:
   state=s['id']
   if not 0<state<65536 or state in rows:raise ValueError('state IDs')
   props=s['properties']
   direction=int(props['rotation']) if 'rotation' in props else {'south':0,'west':4,'north':8,'east':12}[props['facing']]
   if not 0<=direction<16:raise ValueError('banner direction')
   rows[state]=(i,direction)
if len(rows)!=320:raise ValueError('incomplete vanilla banner state report')
with a.output.open('xb') as f:f.write((b'VBD2' if a.facings else b'VBD1')+struct.pack('<IH',a.protocol,len(rows))+b''.join(struct.pack('<HBB',k,*v) if a.facings else struct.pack('<HB',k,v[0]) for k,v in sorted(rows.items())))
print(len(rows),'exact banner state dye bindings')
