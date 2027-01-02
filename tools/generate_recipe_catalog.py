#!/usr/bin/env python3
"""Compact factual crafting rules from owner-authorized official local server.
No assets or Java code included in the output. Unsupported serializers/components
are reported; never derive crafting remainder from a consumption-use component.
"""
import argparse,hashlib,json,pathlib,struct,zipfile,functools,collections
from generate_craft_rules import ident,bounded,zipread
def generate(jar,reports,protocol,expected,oracle):
    actual=hashlib.sha256(jar.read_bytes()).hexdigest()
    if actual!=expected.lower(): raise ValueError("official jar digest mismatch")
    registry=bounded(reports/"registries.json",16*1024*1024)
    entries=json.loads(registry)["minecraft:item"]["entries"]
    ids={k:v["protocol_id"] for k,v in entries.items()}
    if not ids or max(ids.values())>65535: raise ValueError("invalid registry")
    rem={}
    for line in oracle.read_text().splitlines():
        if not line.startswith("REMAINDER "):continue
        _,base,out,count,plain=line.split()
        base,out,count=int(base),int(out),int(count)
        if not (0<base<=65535 and 0<out<=65535 and base not in rem and count==1 and plain=="true"):raise ValueError("unmodeled crafting remainder")
        rem[base]=out
    if not rem:raise ValueError("missing official crafting remainder receipt")
    groups={}; recipes=set();reject=collections.Counter()
    with zipfile.ZipFile(jar) as z:
        def resource(kind,name):
            ns,path=ident(name)
            return json.loads(zipread(z,"data/"+ns+"/"+kind+"/"+path+".json"))
        @functools.lru_cache(maxsize=2048)
        def tag_values(name,seen=()):
            if name in seen or len(seen)>=8:raise ValueError("tag cycle")
            values=resource("tags/item",name).get("values",[])
            if not isinstance(values,list) or len(values)>512:raise ValueError("tag length")
            found=set()
            for v in values:
                required=True
                if isinstance(v,dict) and set(v)<={"id","required"}:required=v.get("required",True);v=v["id"]
                if not isinstance(v,str):raise ValueError("tag entry")
                try:
                    if v.startswith("#"):found.update(tag_values(v[1:],seen+(name,)))
                    elif v in ids and ids[v]>0:found.add(ids[v])
                    else:raise KeyError(v)
                except (KeyError,ValueError):
                    if required:raise
                if len(found)>512:raise ValueError("tag closure")
            return frozenset(found)
        def ingredient(value):
            if isinstance(value,str):
                if value.startswith("#"):return set(tag_values(value[1:]))
                return {ids[value]} if ids.get(value,0)>0 else set()
            if isinstance(value,list) and 1<=len(value)<=512:
                found=set()
                for v in value:
                    if not isinstance(v,str):raise ValueError("nested ingredient")
                    found.update(ingredient(v))
                return found
            raise ValueError("ingredient serializer")
        def group(value):
            v=tuple(sorted(ingredient(value)))
            if not 1<=len(v)<=512:raise ValueError("empty/large ingredient")
            if v not in groups:groups[v]=len(groups)+1
            return groups[v]
        @functools.lru_cache(maxsize=2048)
        def max_stack(name):
            ns,path=ident(name);p=(reports/ns/"components/item"/(path+".json")).resolve()
            if not p.is_relative_to(reports.resolve()):raise ValueError("unsafe report")
            return json.loads(bounded(p,1024*1024))["components"]["minecraft:max_stack_size"]
        for path in sorted(z.namelist()):
            if not path.startswith("data/minecraft/recipe/") or not path.endswith(".json"):continue
            q=json.loads(zipread(z,path));kind=q.get("type")
            if kind not in ("minecraft:crafting_shaped","minecraft:crafting_shapeless"):
                reject[kind]+=1;continue
            try:
                output=q.get("result",{})
                if not isinstance(output,dict) or not {"id"}<=set(output)<={"id","count"}:raise ValueError("component result")
                name=output["id"];amount=output.get("count",1);out=ids[name]
                if not out or type(amount)!=int or not 1<=amount<=min(max_stack(name),99):raise ValueError("result range")
                if kind=="minecraft:crafting_shaped":
                    pattern=q["pattern"];key=q["key"];h=len(pattern);w=len(pattern[0])
                    if not (1<=w<=3 and 1<=h<=3 and all(isinstance(s,str) and len(s)==w for s in pattern)):raise ValueError("shape")
                    # Match the normalized bounding rectangle: blank outer
                    # rows/columns do not consume crafting space.
                    occupied=[(x,y) for y,row in enumerate(pattern) for x,c in enumerate(row) if c!=" "]
                    if not occupied:raise ValueError("empty shape")
                    x0=min(x for x,y in occupied);x1=max(x for x,y in occupied)+1
                    y0=min(y for x,y in occupied);y1=max(y for x,y in occupied)+1
                    pattern=[row[x0:x1] for row in pattern[y0:y1]]
                    w=x1-x0;h=y1-y0
                    g=[group(key[c]) if c!=" " else 0 for row in pattern for c in row]
                else:
                    w=h=0;values=q["ingredients"]
                    if not isinstance(values,list) or not 1<=len(values)<=9:raise ValueError("ingredients")
                    g=sorted(group(v) for v in values)
                recipes.add((out,amount,w,h,*g,*([0]*(9-len(g)))))
            except (KeyError,ValueError,TypeError,IndexError) as err:reject["unsupported: "+str(err)]+=1
    if not 1<=len(recipes)<=4096 or len(groups)>8192:raise ValueError("catalog size")
    # Canonical payload plus source identity is reproducible and small.
    payload=struct.pack(">III",len(groups),len(rem),len(recipes))
    for group_ids,n in sorted(groups.items(),key=lambda x:x[1]):payload+=struct.pack(">H",len(group_ids))+struct.pack(">"+"H"*len(group_ids),*group_ids)
    for base,out in sorted(rem.items()):payload+=struct.pack(">HH",base,out)
    for row in sorted(recipes):payload+=struct.pack(">HHBB9H",*row)
    digest=hashlib.sha256(b"VRC1\0"+bytes.fromhex(actual)+hashlib.sha256(registry).digest()+payload).digest()
    data=b"VRC1"+struct.pack(">I",protocol)+digest+payload
    return data,{"protocol":protocol,"source_sha256":digest.hex(),"table_sha256":hashlib.sha256(data).hexdigest(),"recipes":len(recipes),"groups":len(groups),"remainders":len(rem),"bytes":len(data),"unsupported":dict(reject)}
def main():
    a=argparse.ArgumentParser()
    a.add_argument("--jar",required=True,type=pathlib.Path);a.add_argument("--reports",required=True,type=pathlib.Path)
    a.add_argument("--protocol",required=True,type=int);a.add_argument("--expected-jar-sha",required=True);a.add_argument("--remainder-oracle",required=True,type=pathlib.Path);a.add_argument("--output",required=True,type=pathlib.Path)
    p=a.parse_args();data,receipt=generate(p.jar,p.reports,p.protocol,p.expected_jar_sha,p.remainder_oracle);p.output.write_bytes(data);print(json.dumps(receipt,sort_keys=True))
if __name__=="__main__":main()
