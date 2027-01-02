#!/usr/bin/env python3
import argparse,hashlib,json,pathlib,struct,zipfile
from generate_craft_rules import ident,bounded,zipread
p=argparse.ArgumentParser();p.add_argument('--jar',type=pathlib.Path,required=True);p.add_argument('--expected-jar-sha',required=True);p.add_argument('--reports',type=pathlib.Path,required=True);p.add_argument('--protocol',type=int,required=True);p.add_argument('--output',type=pathlib.Path,required=True);a=p.parse_args()
if not 1<=a.protocol<=0x7fffffff:raise ValueError('protocol')
with a.jar.open('rb') as f:actual=hashlib.file_digest(f,'sha256').hexdigest()
if actual!=a.expected_jar_sha.lower():raise ValueError('jar digest')
raw=bounded(a.reports/'registries.json',16*1024*1024);entries=json.loads(raw)['minecraft:item']['entries'];digest=hashlib.sha256(b'VRA1\0'+bytes.fromhex(actual)+hashlib.sha256(raw).digest());rows={}
if len(entries)>16384:raise ValueError('registry bound')
with zipfile.ZipFile(a.jar) as z:
 def tag_values(name,seen=()):
  if name in seen or len(seen)>=8:raise ValueError('tag recursion')
  ns,path=ident(name);raw=zipread(z,'data/'+ns+'/tags/item/'+path+'.json');digest.update(name.encode()+b'\0'+hashlib.sha256(raw).digest());values=json.loads(raw).get('values',[])
  if not isinstance(values,list) or len(values)>512:raise ValueError('tag bound')
  items=set()
  for v in values:
   if not isinstance(v,str):raise ValueError('tag entry')
   if v.startswith('#'):items.update(tag_values(v[1:],seen+(name,)))
   else:ident(v);items.add(v)
   if len(items)>512:raise ValueError('tag closure bound')
  return items
 for name,v in sorted(entries.items()):
  ns,path=ident(name);f=a.reports/ns/'components'/'item'/(path+'.json')
  if not f.resolve().is_relative_to(a.reports.resolve()):raise ValueError('item path')
  raw=bounded(f,1024*1024);c=json.loads(raw)['components'];digest.update(name.encode()+b'\0'+hashlib.sha256(raw).digest());max_damage=c.get('minecraft:max_damage');id=v['protocol_id']
  if max_damage is None or 'minecraft:unbreakable' in c:continue
  if type(max_damage)is not int or not 1<=max_damage<=0x7fffffff//12 or type(id)is not int or not 1<=id<=0x7fffffff:raise ValueError('durability')
  rows[id,0]=max_damage;repair=c.get('minecraft:repairable')
  if repair is None:continue
  if not isinstance(repair,dict) or set(repair)!={'items'} or not isinstance(repair['items'],str):raise ValueError('repair ingredient')
  value=repair['items'];materials=tag_values(value[1:]) if value.startswith('#') else {value}
  for material in sorted(materials):
   target=entries[material]['protocol_id'];rows[id,target]=max_damage
if not rows or len(rows)>16384:raise ValueError('row bound')
source=digest.digest();data=b'VRA1'+struct.pack('>II',a.protocol,len(rows))+source+b''.join(struct.pack('>III',*key,max_damage) for key,max_damage in sorted(rows.items()));a.output.write_bytes(data);print(json.dumps({'rows':len(rows),'source_sha256':source.hex(),'table_sha256':hashlib.sha256(data).hexdigest()},sort_keys=True))
