#!/usr/bin/env python3
"""Project only exact server-generated numeric identifiers and equip predicates."""
import argparse,json,pathlib
p=argparse.ArgumentParser()
p.add_argument('reports',type=pathlib.Path)
p.add_argument('output',type=pathlib.Path)
a=p.parse_args()
registries=json.loads((a.reports/'registries.json').read_text())
items=registries['minecraft:item']['entries']
entities=registries['minecraft:entity_type']['entries']
rows=[]
for path in sorted((a.reports/'minecraft/components/item').glob('*.json')):
    component=json.loads(path.read_text())['components'].get('minecraft:equippable')
    if not component or component.get('slot') not in ('body','saddle'):continue
    item=items['minecraft:'+path.stem]['protocol_id']
    slot=0 if component['slot']=='saddle' else 1
    allowed=component.get('allowed_entities')
    tag='';ids=[]
    if isinstance(allowed,str) and allowed.startswith('#'):tag=allowed[1:]
    elif isinstance(allowed,str):ids=[entities[allowed]['protocol_id']]
    elif isinstance(allowed,list):ids=sorted(entities[x]['protocol_id'] for x in allowed)
    else: raise SystemExit('unsupported allowed_entities: '+path.name)
    if len(ids)>2 or (bool(tag)==bool(ids)):raise SystemExit('unsupported holder set')
    rows.append((item,slot,tag,*(ids+[0]*(2-len(ids)))))
assert len(rows)==45, len(rows)
a.output.write_text('// Exact Minecraft Java 26.4.1 protocol779 server-generated item EQUIPPABLE slot/allowed_entities facts.\n'+''.join(f'MC_MOUNT_GEAR({item},{slot},"{tag}",{e1},{e2})\n' for item,slot,tag,e1,e2 in sorted(rows)))
