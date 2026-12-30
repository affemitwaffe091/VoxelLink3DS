#!/usr/bin/env python3
"""Project only factual entity/block-entity numeric registry names from an authorized local report."""
import argparse,hashlib,json,pathlib
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('report',type=pathlib.Path);p.add_argument('output',type=pathlib.Path)
p.add_argument('--protocol',type=int,required=True);p.add_argument('--expected-sha256',required=True)
p.add_argument('--authorized',action='store_true',required=True)
a=p.parse_args()
if a.report.stat().st_size>64<<20 or not 0<a.protocol<2**31:raise SystemExit('input bound')
raw=a.report.read_bytes()
if hashlib.sha256(raw).hexdigest()!=a.expected_sha256:raise SystemExit('report digest mismatch')
data=json.loads(raw);rows=[f'VRS1 {a.protocol}']
for k in ('minecraft:entity_type','minecraft:block_entity_type'):
    entries=data[k]['entries'];seen=set()
    if not 0<len(entries)<=1024:raise SystemExit('registry bound')
    for name,value in sorted(entries.items(),key=lambda x:x[1]['protocol_id']):
        n=value['protocol_id']
        if type(n)!=int or not 0<=n<=65535 or n in seen or not isinstance(name,str) or len(name)>192 or not name.startswith('minecraft:') or any(c.isspace() for c in name):raise SystemExit('invalid registry')
        seen.add(n);rows.append(f'{k} {n} {name}')
rows.append('END')
with a.output.open('x') as out:out.write('\n'.join(rows)+'\n')
print(f'{len(rows)-2} factual records sha256 {hashlib.sha256(a.output.read_bytes()).hexdigest()}')
