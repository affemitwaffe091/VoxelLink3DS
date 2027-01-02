#!/usr/bin/env python3
"""Local reviewed cooking recipe/fuel eligibility, no raw assets exported."""
import argparse,hashlib,json,pathlib,struct,zipfile
from generate_craft_rules import ident,bounded,zipread

def main():
 p=argparse.ArgumentParser();p.add_argument('--jar',type=pathlib.Path,required=True);p.add_argument('--expected-jar-sha',required=True);p.add_argument('--reports',type=pathlib.Path,required=True);p.add_argument('--protocol',type=int,required=True);p.add_argument('--recipe',action='append',default=[]);p.add_argument('--fuel',action='append',default=[]);p.add_argument('--brew-fuel',action='append',default=[]);p.add_argument('--output',type=pathlib.Path,required=True);a=p.parse_args()
 if not 1<=a.protocol<=0x7fffffff or len(a.recipe)+len(a.fuel)+len(a.brew_fuel)>1024:raise ValueError('bounds')
 with a.jar.open('rb') as f:actual=hashlib.file_digest(f,'sha256').hexdigest()
 if actual!=a.expected_jar_sha.lower():raise ValueError('jar digest')
 raw=bounded(a.reports/'registries.json',16*1024*1024);entries=json.loads(raw)['minecraft:item']['entries'];digest=hashlib.sha256(b'VFM1\0'+bytes.fromhex(actual)+hashlib.sha256(raw).digest());rows=set()
 def item(name):
  ns,path=ident(name);f=a.reports/ns/'components'/'item'/(path+'.json')
  if not f.resolve().is_relative_to(a.reports.resolve()):raise ValueError('item path')
  raw=bounded(f,1024*1024);digest.update(name.encode()+b'\0'+hashlib.sha256(raw).digest());components=json.loads(raw)['components'];id=entries[name]['protocol_id']
  if type(id)is not int or not 1<=id<=0x7fffffff or any('remainder' in k for k in components):raise ValueError('unsupported item/remainder')
  return id,components
 with zipfile.ZipFile(a.jar) as z:
  for name in sorted(set(a.recipe)):
   ns,path=ident(name);raw=zipread(z,'data/'+ns+'/recipe/'+path+'.json');digest.update(name.encode()+b'\0'+hashlib.sha256(raw).digest());q=json.loads(raw)
   t={'minecraft:smelting':15,'minecraft:blasting':11,'minecraft:smoking':23}.get(q.get('type'))
   ingredient=q.get('ingredient');result=q.get('result',{})
   if not t or not isinstance(ingredient,str) or ingredient.startswith('#') or not isinstance(result,dict) or not 'id' in result:raise ValueError('unsupported recipe')
   id,_=item(ingredient);rows.add((t,0,id))
  for name in sorted(set(a.fuel)):
   id,components=item(name);fuel=components.get('minecraft:cooking_fuel')
   if not isinstance(fuel,dict) or not isinstance(fuel.get('burn_time'),str) or not isinstance(fuel.get('speed_multiplier'),str):raise ValueError('unknown fuel')
   for t in (11,15,23):rows.add((t,1,id))
  for name in sorted(set(a.brew_fuel)):
   id,components=item(name);fuel=components.get('minecraft:brewing_fuel')
   if not isinstance(fuel,dict) or not isinstance(fuel.get('uses'),str) or not isinstance(fuel.get('speed_multiplier'),str):raise ValueError('unknown brewing fuel')
   rows.add((12,4,id))
 if not rows:raise ValueError('empty')
 source=digest.digest();table=b'VFM1'+struct.pack('>II',a.protocol,len(rows))+source+b''.join(struct.pack('>BBHI',t,s,0,i) for t,s,i in sorted(rows));a.output.write_bytes(table)
 print(json.dumps({'rows':len(rows),'source_sha256':source.hex(),'table_sha256':hashlib.sha256(table).hexdigest()},sort_keys=True))
if __name__=='__main__':main()
