#!/usr/bin/env python3
"""Compact all-state default tool mining profile. Factual local API/report data.
Unknown/custom tool components and server tag changes remain non-timed.
"""
import argparse,hashlib,json,math,pathlib,struct,zipfile
def f32(x):
 try:return struct.unpack(">f",struct.pack(">f",x))[0]
 except OverflowError:return float("inf")
def load(p,limit=64*1024*1024):
 if p.stat().st_size>limit:raise ValueError("input bound")
 return p.read_bytes()
def ticks(hard,requires,speed,suitable):
 if hard<=0 or speed<=0:return 0
 progress=f32(f32(f32(speed)/f32(hard))/(30 if suitable else 100))
 if not 0<progress<1:return 0
 n=math.ceil(1/progress)
 if n>12000:return 0
 while n>1 and f32((n-1)*progress)>=1:n-=1
 while n<=12000 and f32(n*progress)<1:n+=1
 return n if n<=12000 else 0
def generate(reports,raw,proto,jar_digest,jar,dynamic=False):
 blocks_data=load(reports/"blocks.json");reg_data=load(reports/"registries.json")
 blocks=json.loads(blocks_data);reg=json.loads(reg_data)
 states={state["id"]:name for name,row in blocks.items() for state in row["states"]}
 if sorted(states)!=list(range(37840)):raise ValueError("wrong 779 state registry")
 hardness={}
 for line in raw.decode().splitlines():
  if "VLCTICKS\t" not in line:continue
  i,name,value,requires=line.split("VLCTICKS\t",1)[1].split("\t")
  i=int(i);hard=float(value)
  if states.get(i)!=name or i in hardness or not math.isfinite(hard) or requires not in ("true","false"):raise ValueError("hardness identity")
  hardness[i]=hard,requires=="true"
 if set(hardness)!=set(states):raise ValueError("incomplete oracle")
 items=reg["minecraft:item"]["entries"];block_ids=reg["minecraft:block"]["entries"]
 tools=[];cache={}
 with zipfile.ZipFile(jar) as z:
  def resolve(value,stack=()):
   if isinstance(value,list):
    out=set()
    for v in value:out.update(resolve(v,stack))
    return out
   optional=False
   if isinstance(value,dict):
    if set(value)-{"id","required"}:raise ValueError("bad tag")
    optional=value.get("required",True)==False;value=value["id"]
   if not isinstance(value,str):raise ValueError("bad block id")
   if value.startswith("#"):
    tag=value[1:]
    if tag in stack or len(stack)>=16 or not tag.startswith("minecraft:") or ".." in tag:raise ValueError("tag cycle")
    if tag in cache:return cache[tag]
    try:
     f=z.getinfo("data/minecraft/tags/block/"+tag.split(":",1)[1]+".json")
     if f.file_size>1024*1024:raise ValueError("tag bytes")
     out=resolve(json.loads(z.read(f))["values"],stack+(tag,))
    except KeyError:
     if optional:return set()
     raise
    if len(out)>65536:raise ValueError("tag cardinality")
    cache[tag]=out;return out
   if value in blocks:return {value}
   if optional:return set()
   raise ValueError("unknown block")
  for name,row in sorted(items.items(),key=lambda x:x[1]["protocol_id"]):
   ns,path=name.split(":",1);file=(reports/ns/"components/item"/(path+".json")).resolve()
   if not file.is_relative_to(reports.resolve()):raise ValueError("unsafe report")
   if not file.exists():continue
   c=json.loads(load(file,1024*1024))["components"];tool=c.get("minecraft:tool")
   if not tool:continue
   item=row["protocol_id"];maximum=c["minecraft:max_damage"]
   if not 0<item<=65535 or not 0<maximum<=65535:raise ValueError("tool max damage")
   rules=[(resolve(r["blocks"]),r.get("speed"),r.get("correct_for_drops")) for r in tool["rules"]]
   tools.append((item,maximum,tool.get("default_mining_speed",1.0),rules))
 if len(tools)!=38:raise ValueError("wrong tool registry")
 zero=(0,)*(len(tools)+1);dynamic_zero=(-1.,)+tuple((0.,False) for _ in zero);profiles={(zero,dynamic_zero) if dynamic else zero:0};mapping=[];supported=0
 # Cache profile by block name and hardness; state IDs share canonical rows.
 calc={}
 for state in range(len(states)):
  name=states[state];hard,requires=hardness[state];key=(name,hard,requires)
  if key not in calc:
   values=[ticks(hard,requires,1.,not requires)];parameters=[(1.,not requires)]
   for _,_,default,rules in tools:
    speed=next((v for names,v,_ in rules if v is not None and name in names),default)
    suitable=not requires or next((v for names,_,v in rules if v is not None and name in names),False)
    values.append(ticks(hard,requires,speed,suitable));parameters.append((f32(speed),bool(suitable)))
   calc[key]=(tuple(values),(f32(hard),)+tuple(parameters)) if dynamic else tuple(values)
  profile=calc[key];supported+=sum(1 for v in (profile[0] if dynamic else profile) if v)
  if profile not in profiles:profiles[profile]=len(profiles)
  mapping.append(profiles[profile])
 if len(profiles)>65535:raise ValueError("profile bound")
 payload=struct.pack(">III",len(cache),len(tools),len(profiles))
 for item,maximum,_,_ in tools:payload+=struct.pack(">II",item,maximum)
 payload+=struct.pack(">"+"H"*len(mapping),*mapping)
 for row,idx in sorted(profiles.items(),key=lambda x:x[1]):
  v=row[0] if dynamic else row;payload+=struct.pack(">"+"H"*len(v),*v)
 if dynamic:
  for row,idx in sorted(profiles.items(),key=lambda x:x[1]):
   raw=row[1];payload+=struct.pack(">f",raw[0])+b"".join(struct.pack(">fB",speed,int(suitable)) for speed,suitable in raw[1:])
 for name,members in sorted(cache.items()):
  key=name.encode();ids=sorted(block_ids[v]["protocol_id"] for v in members)
  payload+=struct.pack(">H",len(key))+key+struct.pack(">I",len(ids))+struct.pack(">"+"I"*len(ids),*ids)
 magic=b"VMT5" if dynamic else b"VMT4"
 digest=hashlib.sha256(magic+b"\0"+bytes.fromhex(jar_digest)+hashlib.sha256(blocks_data).digest()+hashlib.sha256(reg_data).digest()+payload).digest()
 table=magic+struct.pack(">II",proto,len(states))+digest+payload
 return table,{"protocol":proto,"states":len(states),"profiles":len(profiles),"tools":len(tools),"tags":len(cache),"supported_delayed_pairs":supported,"bytes":len(table),"source_sha256":digest.hex(),"table_sha256":hashlib.sha256(table).hexdigest()}
def main():
 a=argparse.ArgumentParser()
 for flag in ("reports","raw","jar","output"):a.add_argument("--"+flag,type=pathlib.Path,required=True)
 a.add_argument("--dynamic",action="store_true");a.add_argument("--protocol",type=int,required=True);a.add_argument("--expected-jar-sha",required=True);p=a.parse_args()
 with p.jar.open("rb") as f:actual=hashlib.file_digest(f,"sha256").hexdigest()
 if actual!=p.expected_jar_sha.lower():raise ValueError("jar digest")
 data,receipt=generate(p.reports,load(p.raw,16*1024*1024),p.protocol,actual,p.jar,p.dynamic)
 p.output.write_bytes(data);print(json.dumps(receipt,sort_keys=True))
if __name__=="__main__":main()
