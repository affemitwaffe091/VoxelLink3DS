#!/usr/bin/env python3
"""Independently project factual numeric sound IDs from an exact server-generated report.
No recordings, music, or official implementation code are included."""
import argparse,hashlib,json,pathlib
p=argparse.ArgumentParser();p.add_argument('report',type=pathlib.Path);p.add_argument('output',type=pathlib.Path);a=p.parse_args()
raw=a.report.read_bytes();assert hashlib.sha256(raw).hexdigest()=='de18f1950162ddd3546d9d0e1b6adf9160b471f70773b196a3a632c7ed88c8d3'
entries=json.loads(raw)['minecraft:sound_event']['entries'];safe=('block.','entity.','item.','weather.','ui.','particle.','enchant.','ambient.')
exclude=('music','jukebox','note_block','goat_horn','record','song','sing','instrument','melody')
selected=[]
for k,v in entries.items():
    n=k.removeprefix('minecraft:')
    if n.startswith(safe) and not any(x in n for x in exclude):selected.append((v['protocol_id'],k))
assert len(set(i for i,_ in selected))==len(selected) and all(0<=i<65536 for i,_ in selected)
a.output.write_text('// Factual registry IDs from independently run official Vanilla 26.4/26.4.1 reports.\n// SHA256 de18f1950162ddd3546d9d0e1b6adf9160b471f70773b196a3a632c7ed88c8d3; nonmusical event names only.\n'+''.join(f'{{{i},"{k}"}},\n' for i,k in sorted(selected)))
print(len(selected),'nonmusical sound IDs')
