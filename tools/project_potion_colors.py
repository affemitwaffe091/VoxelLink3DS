#!/usr/bin/env python3
"""Validate factual public API color witness against exact server registry IDs."""
import hashlib,json,pathlib,sys
registry,oracle,out,groups_out=map(pathlib.Path,sys.argv[1:]);raw=registry.read_bytes()
assert hashlib.sha256(raw).hexdigest()=='de18f1950162ddd3546d9d0e1b6adf9160b471f70773b196a3a632c7ed88c8d3'
report=json.loads(raw);entries=report['minecraft:potion']['entries'];items=report['minecraft:item']['entries'];rows={};empty=None;groups={}
for line in oracle.read_text().splitlines():
 p=line.split('\t')
 if p[0]=='VLC_POTION_COLOR':
  assert len(p)==4 and p[2] in entries and int(p[1])==entries[p[2]]['protocol_id'] and len(p[3])==6 and int(p[3],16)<=0xffffff and int(p[1]) not in rows
  rows[int(p[1])]=(p[2],p[3])
 elif p[0]=='VLC_EMPTY_POTION_COLOR':
  assert len(p)==2 and len(p[1])==6 and empty is None;empty=p[1]
assert len(rows)==len(entries)==48 and empty is not None
# The matching generated item prototype report is authoritative; bootstrap-only
# Item.components() is not bound until data loading. Validate all IDs by name.
component_root=registry.parent/'minecraft/components/item';seen=set();cooldowns=0
for name,entry in items.items():
 assert name.startswith('minecraft:') and name[10:] not in seen;seen.add(name[10:])
 proto=json.loads((component_root/(name[10:]+'.json')).read_text())
 component=proto['components'].get('minecraft:use_cooldown')
 if component is not None:
  cooldowns+=1;assert isinstance(component.get('seconds'),(int,float)) and component['seconds']>0
  if 'cooldown_group' in component:
   assert isinstance(component['cooldown_group'],str) and ':' in component['cooldown_group'];groups[entry['protocol_id']]=component['cooldown_group']
assert len(seen)==len(items)==1686 and len(list(component_root.glob('*.json')))==len(items)
print('Default cooldown components',cooldowns,'among',len(seen),'exact prototype reports')
out.write_text('// Factual exact PotionContents.getColor() observation, matching official local 779 registry.\n'+''.join('{'+str(i)+',0x'+rgb+'}, // '+name+'\n' for i,(name,rgb) in sorted(rows.items()))+'#define VCL_POTION_EMPTY_RGB 0x'+empty+'u\n')
print('Canonical potion color witness',len(rows),'empty',empty,'sha256',hashlib.sha256(out.read_bytes()).hexdigest())

groups_out.write_text('// Factual default item UseCooldown component explicit group overrides, all 1686 prototypes observed.\n'+''.join('{'+str(i)+',"'+g+'"},\n' for i,g in sorted(groups.items())))
print('Default cooldown group overrides',len(groups),'sha256',hashlib.sha256(groups_out.read_bytes()).hexdigest())
