#!/usr/bin/env python3
"""Project default tool component rules and block tags from exact local Vanilla data."""
import argparse,hashlib,json,math,pathlib,struct,zipfile
from build_table import reviewed
TOOLS={f"minecraft:{tier}_{kind}" for tier in ("wooden","stone","iron") for kind in ("pickaxe","axe","shovel")}
def f32(x):return struct.unpack(">f",struct.pack(">f",x))[0]
def member_id(s):
    if not isinstance(s,str) or not s.startswith("minecraft:") or any(c not in "abcdefghijklmnopqrstuvwxyz0123456789_:/.-" for c in s) or ".." in s:raise ValueError("identifier")
    return s
def bounded(path,limit):
    if path.stat().st_size>limit:raise ValueError("input bound")
    return path.read_bytes()
def build(reports,raw,proto,jar_digest,jar):
    blocks=bounded(reports/"blocks.json",64*1024*1024);registries=bounded(reports/"registries.json",32*1024*1024)
    blocks_json=json.loads(blocks);states=reviewed(blocks_json);registry_json=json.loads(registries);items=registry_json["minecraft:item"]["entries"]; block_ids=registry_json["minecraft:block"]["entries"]
    data_hash=hashlib.sha256();data_hash.update(b"VMT3\0"+bytes.fromhex(jar_digest)+hashlib.sha256(blocks).digest()+hashlib.sha256(registries).digest()+hashlib.sha256(raw).digest())
    hardness={};rows={};cache={};durability={}
    for line in raw.decode().splitlines():
        if "VLCTICKS\t" not in line:continue
        row=line.split("VLCTICKS\t",1)[1].split("\t")
        if len(row)!=4:raise ValueError("hardness record")
        state,name,value,requires=row;state=int(state);value=float(value)
        if states.get(state)!=name or state in hardness or not math.isfinite(value) or requires not in ("true","false"):raise ValueError("hardness identity")
        hardness[state]=(value,requires=="true")
    if set(hardness)!=set(states):raise ValueError("incomplete observations")
    with zipfile.ZipFile(jar) as z:
        def resolve(value,stack=()):
            if isinstance(value,list):
                out=set()
                for v in value:out.update(resolve(v,stack))
                return out
            optional=False
            if isinstance(value,dict):
                if set(value)-{"id","required"}:raise ValueError("tag reference")
                optional=value.get("required",True)==False;value=value["id"]
            if value.startswith("#"):
                tag=member_id(value[1:])
                if tag in stack or len(stack)>=16:raise ValueError("tag cycle")
                if tag in cache:return cache[tag]
                path="data/minecraft/tags/block/"+tag.split(":",1)[1]+".json"
                try:info=z.getinfo(path)
                except KeyError:
                    if optional:return set()
                    raise
                if info.file_size>1024*1024:raise ValueError("tag bound")
                content=z.read(info);data_hash.update(path.encode()+hashlib.sha256(content).digest())
                doc=json.loads(content);out=resolve(doc["values"],stack+(tag,))
                if len(out)>65536:raise ValueError("tag count")
                cache[tag]=out;return out
            name=member_id(value)
            if name not in blocks_json:
                if optional:return set()
                raise ValueError("unknown tag block")
            return {name}
        for tool in sorted(TOOLS):
            item=items[tool]["protocol_id"];path=reports/"minecraft/components/item"/(tool.split(":")[1]+".json")
            content=bounded(path,1024*1024);data_hash.update(tool.encode()+hashlib.sha256(content).digest())
            components=json.loads(content)["components"];component=components["minecraft:tool"];maximum=components["minecraft:max_damage"]
            if type(maximum) is not int or maximum<=0 or maximum>0x7fffffff:raise ValueError("tool durability")
            durability[item]=maximum
            rules=[(resolve(rule["blocks"]),rule.get("speed"),rule.get("correct_for_drops")) for rule in component["rules"]]
            for state,name in states.items():
                hard,requires=hardness[state]
                if hard<=0:continue
                speed=next((v for names,v,_ in rules if v is not None and name in names),component.get("default_mining_speed",1.0))
                suitable=not requires or next((v for names,_,v in rules if v is not None and name in names),False)
                if not math.isfinite(speed) or speed<=0 or type(suitable) is not bool:raise ValueError("tool rule")
                progress=f32(f32(f32(speed)/f32(hard))/(30 if suitable else 100))
                if not 0<progress<1:continue # instant/unbreakable not a delayed stop
                n=math.ceil(1/progress)
                while n>1 and f32((n-1)*progress)>=1:n-=1
                while n<=12000 and f32(n*progress)<1:n+=1
                if 1<=n<=12000:rows[item,state]=n
    encoded=b"".join(struct.pack(">III",item,state,rows[item,state]) for item,state in sorted(rows))
    tags=b""
    for name,members in sorted(cache.items()):
        key=name.encode();ids=sorted(block_ids[v]["protocol_id"] for v in members)
        tags+=struct.pack(">H",len(key))+key+struct.pack(">I",len(ids))+b"".join(struct.pack(">I",v) for v in ids)
    durability_bytes=b"".join(struct.pack(">II",item,maximum) for item,maximum in sorted(durability.items()))
    data_hash.update(encoded);data_hash.update(tags);data_hash.update(durability_bytes);digest=data_hash.digest()
    table=b"VMT3"+struct.pack(">II",proto,len(rows))+digest+struct.pack(">II",len(cache),len(durability))+encoded+tags+durability_bytes
    return table,{"reviewed_states":len(states),"tools":len(TOOLS),"builtin_tags":len(cache),"rows":len(rows),"source_sha256":digest.hex(),"table_sha256":hashlib.sha256(table).hexdigest(),"bytes":len(table)}
def main():
    a=argparse.ArgumentParser()
    for flag in ("reports","raw","jar","output"):a.add_argument("--"+flag,type=pathlib.Path,required=True)
    a.add_argument("--protocol",type=int,required=True);a.add_argument("--expected-jar-sha",required=True);p=a.parse_args()
    if not 1<=p.protocol<=0x7fffffff:a.error("protocol")
    with p.jar.open("rb") as f:actual=hashlib.file_digest(f,"sha256").hexdigest()
    if actual!=p.expected_jar_sha.lower():a.error("jar digest")
    table,receipt=build(p.reports,bounded(p.raw,16*1024*1024),p.protocol,actual,p.jar);p.output.write_bytes(table);print(json.dumps(receipt,sort_keys=True))
if __name__=="__main__":main()
