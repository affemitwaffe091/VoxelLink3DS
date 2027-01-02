#!/usr/bin/env python3
import argparse,hashlib,itertools,json,pathlib,struct,zipfile
from generate_craft_rules import ident,bounded,zipread
p=argparse.ArgumentParser();p.add_argument('--jar',type=pathlib.Path,required=True);p.add_argument('--expected-jar-sha',required=True);p.add_argument('--reports',type=pathlib.Path,required=True);p.add_argument('--protocol',type=int,required=True);p.add_argument('--recipe',action='append',required=True);p.add_argument('--output',type=pathlib.Path,required=True);a=p.parse_args()
if not 1<=a.protocol<=0x7fffffff or not 1<=len(a.recipe)<=128:raise ValueError('bounds')
with a.jar.open('rb') as f:actual=hashlib.file_digest(f,'sha256').hexdigest()
if actual!=a.expected_jar_sha.lower():raise ValueError('jar digest')
raw=bounded(a.reports/'registries.json',16*1024*1024);entries=json.loads(raw)['minecraft:item']['entries'];digest=hashlib.sha256(b'VSM1\0'+bytes.fromhex(actual)+hashlib.sha256(raw).digest());rows=set()
def item(name):
 ns,path=ident(name);f=a.reports/ns/'components'/'item'/(path+'.json')
 if not f.resolve().is_relative_to(a.reports.resolve()):raise ValueError('item path')
 raw=bounded(f,1024*1024);digest.update(name.encode()+b'\0'+hashlib.sha256(raw).digest());c=json.loads(raw)['components'];id=entries[name]['protocol_id']
 if type(id)is not int or not 1<=id<=0x7fffffff or any('remainder' in k for k in c):raise ValueError('unsupported item/remainder')
 return id
with zipfile.ZipFile(a.jar) as z:
 def resource(kind,name):
  ns,path=ident(name);raw=zipread(z,'data/'+ns+'/'+kind+'/'+path+'.json');digest.update(name.encode()+b'\0'+hashlib.sha256(raw).digest());return json.loads(raw)
 def ingredients(value):
  if not isinstance(value,str):raise ValueError('unsupported ingredient')
  options=resource('tags/item',value[1:]).get('values',[]) if value.startswith('#') else [value]
  if not isinstance(options,list) or not 1<=len(options)<=64 or any(not isinstance(x,str) or x.startswith('#') for x in options):raise ValueError('unsupported tag')
  return [item(x) for x in sorted(set(options))]
 for name in sorted(set(a.recipe)):
  q=resource('recipe',name);result=q.get('result',{})
  if q.get('type')!='minecraft:smithing_transform' or not isinstance(result,dict) or set(result)!={'id'}:raise ValueError('unsupported transform')
  output=item(result['id']);choices=[ingredients(q[x]) for x in ('template','base','addition')]
  for combination in itertools.product(*choices):
   rows.add((*combination,output))
   if len(rows)>4096:raise ValueError('row bound')
source=digest.digest();data=b'VSM1'+struct.pack('>II',a.protocol,len(rows))+source+b''.join(struct.pack('>4I',*r) for r in sorted(rows));a.output.write_bytes(data);print(json.dumps({'rows':len(rows),'source_sha256':source.hex(),'table_sha256':hashlib.sha256(data).hexdigest()},sort_keys=True))
