#!/usr/bin/env python3
"""Project only factual local block-state IDs and fluid levels. No game assets."""
import argparse,hashlib,json,pathlib,struct
def run(path,output,protocol,slabs=False):
    if path.stat().st_size>64*1024*1024: raise ValueError("report size")
    blocks=json.loads(path.read_bytes());rows={}
    for name,obj in blocks.items():
        for state in obj["states"]:
            sid=state["id"];props=state.get("properties",{})
            if type(sid) is not int or not 0<=sid<65536 or sid in rows: raise ValueError("state ID")
            v=0
            if name in ("minecraft:air","minecraft:cave_air","minecraft:void_air"): v=1
            elif name in ("minecraft:water","minecraft:lava"):
                level=int(props["level"])
                if not 0<=level<=15: raise ValueError("fluid level")
                v=(16 if name=="minecraft:water" else 32)+level
            elif props.get("waterlogged")=="true":
                v=3 if slabs and name.endswith("_slab") and props.get("type")=="bottom" else 4 if slabs and name.endswith("_slab") and props.get("type")=="top" else 2
            rows[sid]=v
    if not rows: raise ValueError("empty report")
    table=bytearray(max(rows)+1)
    for sid,v in rows.items():table[sid]=v
    for base in (16,32):
        if sorted(v for v in table if base<=v<base+16)!=list(range(base,base+16)):raise ValueError("missing or duplicate fluid level")
    data=b"VFL1"+struct.pack("<II",protocol,len(table))+table
    with output.open("xb") as f:f.write(data)
    return dict(entries=len(table),water=sum(16<=v<=31 for v in table),lava=sum(32<=v<=47 for v in table),complex=table.count(2),waterlogged_slabs=table.count(3)+table.count(4),sha256=hashlib.sha256(data).hexdigest())
if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--authorized",action="store_true",required=True)
    p.add_argument("--blocks",type=pathlib.Path,required=True)
    p.add_argument("--output",type=pathlib.Path,required=True)
    p.add_argument("--protocol",type=int,required=True)
    p.add_argument("--slabs",action="store_true")
    a=p.parse_args()
    if not 0<a.protocol<2**32:raise ValueError("protocol")
    print(json.dumps(run(a.blocks,a.output,a.protocol,a.slabs),sort_keys=True))
