#!/usr/bin/env python3
"""Factual exact sound event IDs only; no audio assets."""
import argparse,pathlib,json,re
p=argparse.ArgumentParser();p.add_argument('--registries',type=pathlib.Path,required=True);p.add_argument('--output',type=pathlib.Path,required=True);p.add_argument('--protocol',type=int,required=True);p.add_argument('--authorized',action='store_true',required=True);a=p.parse_args()
if a.registries.stat().st_size>64*1024*1024:raise ValueError("registry size")
sound=json.loads(a.registries.read_bytes())['minecraft:sound_event']['entries']
catalog=(pathlib.Path(__file__).resolve().parent.parent/'include/official_sound_catalog.inc').read_text()
names=re.findall(r'MC_SOUND\(\d+, "([^"]+)"',catalog)
rows=[(sound[n]['protocol_id'],n) for n in names]
if len(set(i for i,n in rows))!=len(rows) or any(type(i) is not int or not 0<=i<65536 for i,n in rows):raise ValueError("sound ID")
with a.output.open('x') as out:
    out.write('VSE1 '+str(a.protocol)+'\n')
    for i,n in sorted(rows):out.write(f'{i} {n}\n')
    out.write('END\n')
print(f"{len(rows)} exact sound IDs; no sound assets")
