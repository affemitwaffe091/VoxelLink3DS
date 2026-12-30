#!/usr/bin/env python3
import hashlib,json,pathlib,sys,tempfile,zipfile
sys.dont_write_bytecode=True
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]/'tools'))
from generate_grid_craft_rules import convert,expand_reviewed
with tempfile.TemporaryDirectory() as tmp:
    root=pathlib.Path(tmp);jar=root/'fixture.zip';reports=root/'reports'
    comp=reports/'minecraft/components/item';comp.mkdir(parents=True)
    (reports/'registries.json').write_text(json.dumps({'minecraft:item':{'entries':{'minecraft:x':{'protocol_id':9},'minecraft:y':{'protocol_id':10},'minecraft:z':{'protocol_id':11}}}}))
    def item(name,extra={}):
        (comp/(name+'.json')).write_text(json.dumps({'components':{'minecraft:max_stack_size':64,**extra}}))
    item('x');item('y');item('z')
    def make(pattern):
        with zipfile.ZipFile(jar,'w') as z:
            z.writestr('data/minecraft/recipe/test.json',json.dumps({'type':'minecraft:crafting_shaped','pattern':pattern,'key':{'X':'minecraft:x','Y':'minecraft:y'},'result':{'id':'minecraft:z'}}))
        return hashlib.sha256(jar.read_bytes()).hexdigest()
    digest=make(['XY'])
    table,receipt=convert(jar,reports,779,digest,['minecraft:test=minecraft:x,minecraft:y'])
    assert len(table)==44+4*24 and receipt['patterns']==4 # top/bottom and mirrored
    def reject(sha,pair):
        try:convert(jar,reports,779,sha,[pair])
        except ValueError:return
        raise AssertionError('unexpected acceptance')
    reject(digest,'minecraft:test=minecraft:y,minecraft:x')
    item('x',{'minecraft:use_remainder':{}})
    reject(digest,'minecraft:test=minecraft:x,minecraft:y')
    item('x')
    with zipfile.ZipFile(jar,'w') as z:
        z.writestr('data/minecraft/tags/item/material.json',json.dumps({'values':['minecraft:x','minecraft:y','#minecraft:unknown']}))
        z.writestr('data/minecraft/recipe/test.json',json.dumps({'type':'minecraft:crafting_shaped','pattern':['XX'],'key':{'X':'#minecraft:material'},'result':{'id':'minecraft:z'}}))
    digest=hashlib.sha256(jar.read_bytes()).hexdigest()
    pairs=expand_reviewed(jar,reports,digest,['minecraft:test'])
    assert pairs==['minecraft:test=minecraft:x,minecraft:x','minecraft:test=minecraft:y,minecraft:y']
    table,receipt=convert(jar,reports,779,digest,pairs);assert receipt['patterns']==4
    item('y',{'minecraft:use_remainder':{}})
    assert expand_reviewed(jar,reports,digest,['minecraft:test'])==pairs[:1]
    try:expand_reviewed(jar,reports,'0'*64,['minecraft:test'])
    except ValueError:pass
    else:raise AssertionError('digest gate')
    item('y');digest=make(['XXX'])
    reject(digest,'minecraft:test=minecraft:x,minecraft:y')
print('PASS 2x2 shaped translations/mirror, remainder and shape guards')
