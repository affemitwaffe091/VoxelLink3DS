#!/usr/bin/env python3
"""Project locally observed numeric target geometry and metadata IDs only."""
import argparse,hashlib,json,math,pathlib
p=argparse.ArgumentParser();p.add_argument('--registry',type=pathlib.Path,required=True);p.add_argument('--raw',type=pathlib.Path,required=True);p.add_argument('--output',type=pathlib.Path,required=True);a=p.parse_args()
if a.raw.stat().st_size>1024*1024 or a.registry.stat().st_size>32*1024*1024:p.error('input bounds')
registry=a.registry.read_bytes();reg=json.loads(registry)['minecraft:entity_type']['entries'];raw=a.raw.read_bytes();rows={}
for line in raw.decode().splitlines():
 if 'TARGET_BOUNDS\t' not in line:continue
 i,n,w,h,bw,bh,idx,mode,scaled=line.split('TARGET_BOUNDS\t',1)[1].split('\t');i=int(i);idx=int(idx);mode=int(mode)
 if i in rows or reg.get(n,{}).get('protocol_id')!=i:raise ValueError('type identity')
 dims=list(map(float,(w,h,bw,bh)))
 if not all(math.isfinite(x) and 0<x<=16 for x in dims) or mode not in range(5) or scaled not in ('true','false') or ((idx<0)!=(mode in (0,3))) or idx>63:raise ValueError('bounds/type')
 rows[i]=f'    {{{i},{float(w)!r},{float(h)!r},{float(bw)!r},{float(bh)!r},{idx},{mode},{scaled}}}, // {n}'
a.output.write_text('// Reviewed 26.4.1 numeric local server observations; no assets or game code.\n// Registry SHA256 '+hashlib.sha256(registry).hexdigest()+'\n'+'\n'.join(rows[i] for i in sorted(rows))+'\n')
print('reviewed target types',len(rows),'table digest',hashlib.sha256(a.output.read_bytes()).hexdigest())
