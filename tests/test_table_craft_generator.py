#!/usr/bin/env python3
import hashlib,json,pathlib,sys,tempfile,zipfile
sys.dont_write_bytecode=True
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]/'tools'))
from generate_table_craft_rules import convert,expand_reviewed
with tempfile.TemporaryDirectory() as tmp:
 root=pathlib.Path(tmp);jar=root/'fixture.zip';reports=root/'reports';comp=reports/'minecraft/components/item';comp.mkdir(parents=True)
 (reports/'registries.json').write_text(json.dumps({'minecraft:item':{'entries':{'minecraft:x':{'protocol_id':9},'minecraft:y':{'protocol_id':10}}}}))
 for name in ('x','y'):(comp/(name+'.json')).write_text(json.dumps({'components':{'minecraft:max_stack_size':64}}))
 with zipfile.ZipFile(jar,'w') as z:
  z.writestr('data/minecraft/tags/item/material.json',json.dumps({'values':['#minecraft:inner']}))
  z.writestr('data/minecraft/tags/item/inner.json',json.dumps({'values':['minecraft:x']}))
  z.writestr('data/minecraft/recipe/test.json',json.dumps({'type':'minecraft:crafting_shaped','pattern':['XXX','X X','XXX'],'key':{'X':'#minecraft:material'},'result':{'id':'minecraft:y'}}))
 digest=hashlib.sha256(jar.read_bytes()).hexdigest();pairs=expand_reviewed(jar,reports,digest,['minecraft:test'])
 assert len(pairs)==1 and len(pairs[0].split(','))==8
 data,receipt=convert(jar,reports,779,digest,pairs);assert len(data)==88 and receipt['patterns']==1
 (comp/'x.json').write_text(json.dumps({'components':{'minecraft:max_stack_size':64,'minecraft:use_remainder':{}}}))
 try:convert(jar,reports,779,digest,pairs)
 except ValueError:pass
 else:raise AssertionError('unsafe remainder')
 (comp/'x.json').write_text(json.dumps({'components':{'minecraft:max_stack_size':64,'minecraft:use_remainder':{'id':'minecraft:y'}}}))
 data,receipt=convert(jar,reports,779,digest,pairs,True);assert data[:4]==b'VCT2' and len(data)==124
print('PASS 3x3 bounded nested tag closure, ring pattern and remainder hold')
