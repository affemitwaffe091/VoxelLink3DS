#!/usr/bin/env python3
import argparse,hashlib,json,pathlib,struct
from generate_craft_rules import ident,bounded
p=argparse.ArgumentParser();p.add_argument('--jar',type=pathlib.Path,required=True);p.add_argument('--expected-jar-sha',required=True);p.add_argument('--reports',type=pathlib.Path,required=True);p.add_argument('--protocol',type=int,required=True);p.add_argument('--output',type=pathlib.Path,required=True);p.add_argument('--transfer-output',type=pathlib.Path);a=p.parse_args()
if not 1<=a.protocol<=0x7fffffff:raise ValueError('protocol')
with a.jar.open('rb') as f:actual=hashlib.file_digest(f,'sha256').hexdigest()
if actual!=a.expected_jar_sha.lower():raise ValueError('jar digest')
raw=bounded(a.reports/'registries.json',16*1024*1024);entries=json.loads(raw)['minecraft:item']['entries'];digest=hashlib.sha256(b'VET1\0'+bytes.fromhex(actual)+hashlib.sha256(raw).digest());ids=[];transfer=[]
if len(entries)>16384:raise ValueError('registry bound')
for name,v in sorted(entries.items()):
 ns,path=ident(name);f=a.reports/ns/'components'/'item'/(path+'.json')
 if not f.resolve().is_relative_to(a.reports.resolve()):raise ValueError('item path')
 raw=bounded(f,1024*1024);c=json.loads(raw)['components'];digest.update(name.encode()+b'\0'+hashlib.sha256(raw).digest())
 val=c.get('minecraft:enchantable');id=v['protocol_id']
 if type(id)is int and 1<=id<=0x7fffffff and 'minecraft:equippable' not in c:transfer.append(id)
 if val is not None:
  if not isinstance(val,dict) or set(val)!={'value'} or type(val['value']) is not int or val['value']<=0 or type(id) is not int or not 1<=id<=0x7fffffff:raise ValueError('invalid enchantability')
  ids.append(id)
if not ids or len(ids)!=len(set(ids)):raise ValueError('empty or duplicate')
source=digest.digest();data=b'VET1'+struct.pack('>II',a.protocol,len(ids))+source+b''.join(struct.pack('>I',i) for i in sorted(ids));a.output.write_bytes(data);print(json.dumps({'rows':len(ids),'source_sha256':source.hex(),'table_sha256':hashlib.sha256(data).hexdigest()},sort_keys=True))

if a.transfer_output:
 if not transfer or len(transfer)!=len(set(transfer)):raise ValueError('transfer identities')
 source=hashlib.sha256(b'VIT1\0'+digest.digest()).digest();data=b'VIT1'+struct.pack('>II',a.protocol,len(transfer))+source+b''.join(struct.pack('>I',i) for i in sorted(transfer));a.transfer_output.write_bytes(data);print(json.dumps({'rows':len(transfer),'source_sha256':source.hex(),'table_sha256':hashlib.sha256(data).hexdigest()},sort_keys=True))
