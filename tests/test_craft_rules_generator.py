#!/usr/bin/env python3
import hashlib,json,pathlib,sys,tempfile,zipfile
sys.dont_write_bytecode=True
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]/'tools'))
from generate_craft_rules import convert
with tempfile.TemporaryDirectory() as tmp:
    root=pathlib.Path(tmp);jar=root/'fixture.zip';reports=root/'reports'
    comp=reports/'minecraft/components/item';comp.mkdir(parents=True)
    (reports/'registries.json').write_text(json.dumps({'minecraft:item':{'entries':{'minecraft:x':{'protocol_id':9},'minecraft:y':{'protocol_id':10},'minecraft:z':{'protocol_id':11}}}}))
    def item(name,extra={}):
        (comp/(name+'.json')).write_text(json.dumps({'components':{'minecraft:max_stack_size':64,**extra}}))
    item('x');item('y');item('z')
    def make(ingredients):
        with zipfile.ZipFile(jar,'w') as z:
            z.writestr('data/minecraft/recipe/test.json',json.dumps({'type':'minecraft:crafting_shapeless','ingredients':ingredients,'result':{'id':'minecraft:y','count':4}}))
            z.writestr('data/minecraft/tags/item/input.json',json.dumps({'values':['minecraft:x']}))
        return hashlib.sha256(jar.read_bytes()).hexdigest()
    digest=make(['#minecraft:input'])
    table,receipt=convert(jar,reports,779,digest,['minecraft:test=minecraft:x'])
    assert len(table)==54 and receipt['rules']==1
    def reject(sha,pair):
        try:convert(jar,reports,779,sha,[pair])
        except ValueError:return
        raise AssertionError('unexpected acceptance')
    reject('00'*32,'minecraft:test=minecraft:x')
    reject(digest,'minecraft:test=minecraft:z')
    item('x',{'minecraft:use_remainder':{}})
    reject(digest,'minecraft:test=minecraft:x')
    item('x');digest=make(['minecraft:x','minecraft:x'])
    reject(digest,'minecraft:test=minecraft:x')
print('PASS explicit recipe generator digest, membership, remainder and shape guards')
