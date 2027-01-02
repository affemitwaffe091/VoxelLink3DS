#!/usr/bin/env python3
"""Emit factual menu-slot projection from local official server reports (779)."""
import argparse,json,pathlib
def read(p):
    if p.stat().st_size>16*1024*1024: raise ValueError(f"Oversize report: {p.name}")
    return json.loads(p.read_bytes())
def main():
    a=argparse.ArgumentParser()
    a.add_argument("reports",type=pathlib.Path)
    a.add_argument("output",type=pathlib.Path)
    a.add_argument("--durability",type=pathlib.Path)
    a.add_argument("--fuel",type=pathlib.Path)
    a.add_argument("--tool",type=pathlib.Path)
    args=a.parse_args(); root=args.reports.resolve()
    entries=read(root/"registries.json")["minecraft:item"]["entries"]
    ids=sorted(v["protocol_id"] for v in entries.values())
    if ids!=list(range(1686)): raise ValueError("Not exact protocol 779 item registry")
    groups={v:[] for v in (5,6,7,8,45)};damage={};fuel={0:[],1:[]};tool=[]
    slots={"head":5,"chest":6,"legs":7,"feet":8,"offhand":45}
    for key,v in entries.items():
        ns,path=key.split(":",1)
        if ns!="minecraft": raise ValueError("Unexpected namespace")
        item=(root/ns/"components/item"/(path+".json")).resolve()
        if not item.is_relative_to(root): raise ValueError("Unsafe item path")
        if not item.exists(): continue
        comps=read(item)["components"];e=comps.get("minecraft:equippable",{})
        if "minecraft:tool" in comps:tool.append(v["protocol_id"])
        if "minecraft:cooking_fuel" in comps:fuel[0].append(v["protocol_id"])
        if "minecraft:brewing_fuel" in comps:fuel[1].append(v["protocol_id"])
        dur=comps.get("minecraft:max_damage",0)
        if dur:
            if type(dur)!=int or not 1<=dur<=65535:raise ValueError("Invalid default durability")
            damage.setdefault(dur,[]).append(v["protocol_id"])
        target=slots.get(e.get("slot"))
        if target and "allowed_entities" not in e: groups[target].append(v["protocol_id"])
    if [len(groups[i]) for i in groups]!=[16,8,7,7,1]: raise ValueError("Unexpected slot counts")
    text="// Generated factual ID->player inventory menu slot mapping, protocol 779.\n// Data source: local official 26.4.1 server report minecraft:item + components/item.\n// See tools/generate_equipment_slots.py. Not a resource or asset distribution.\n"
    for slot,items in groups.items():text+=" ".join(f"case {i}:" for i in sorted(items))+f" return {slot};\n"
    args.output.write_text(text)
    if args.durability:
        if sum(map(len,damage.values()))!=84:raise ValueError("Unexpected durability count")
        text="// Generated factual item default max_damage, exact protocol 779.\n// Source: official local 26.4.1 server reports minecraft:item + components/item.\n"
        for dur,items in sorted(damage.items()):text+=" ".join(f"case {i}:" for i in sorted(items))+f" return {dur};\n"
        args.durability.write_text(text)
    if args.fuel:
        if [len(fuel[k]) for k in (0,1)]!=[347,1]:raise ValueError("Unexpected fuel count")
        def expr(ids):
            ids=sorted(ids);groups=[];a=b=ids[0]
            for i in ids[1:]:
                if i==b+1:b=i
                else:groups.append((a,b));a=b=i
            groups.append((a,b))
            return "||".join(f"(id>={a}&&id<={b})" if a!=b else f"id=={a}" for a,b in groups)
        text="// Generated factual default fuel components; official local 26.4.1 report, protocol 779.\n"
        for k in (1,0):text+=f"if(kind=={k})return "+expr(fuel[k])+";\n"
        args.fuel.write_text(text)
    if args.tool:
        if len(tool)!=38:raise ValueError("Unexpected tool count")
        text="// Generated factual default tool component IDs; official local 26.4.1, protocol 779.\n"+" ".join(f"case {id}:" for id in sorted(tool))+" return false;\n"
        args.tool.write_text(text)
if __name__=="__main__":main()
