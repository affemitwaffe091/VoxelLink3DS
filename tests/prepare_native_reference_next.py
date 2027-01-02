#!/usr/bin/env python3
import hashlib,json,sys
report,recipes,output=sys.argv[1:]
raw=open(report,'rb').read()
assert hashlib.sha256(raw).hexdigest()=="a1a8a7c79070db4f96a3798320f0afc137fbc66ce5f9fd1f0b3b7e36059ecc60"
assert hashlib.sha256(open(recipes,'rb').read()).hexdigest()=="b95f190983f41cac783492a1e0bc5cf18d7a6355c0b707167945d553ab5c38e7"
data=json.loads(raw)
with open(output,'w') as out:
    for registry in ("minecraft:item","minecraft:recipe_serializer"):
        for row in data["registries"][registry]:
            print("entry",registry,row["raw"],row["name"],file=out)
    for registry,rows in data["tags"].items():
        for tag,members in rows.items():
            assert len(members)==len(set(members))
            print("tag",registry,len(members),tag,*members,file=out)
