#!/usr/bin/env python3
import argparse,hashlib,json,pathlib,struct
p=argparse.ArgumentParser();p.add_argument('--registries',type=pathlib.Path,required=True);p.add_argument('--raw',type=pathlib.Path,required=True);p.add_argument('--jar',type=pathlib.Path,required=True);p.add_argument('--expected-jar-sha',required=True);p.add_argument('--protocol',type=int,required=True);p.add_argument('--output',type=pathlib.Path,required=True);a=p.parse_args()
if not 1<=a.protocol<=0x7fffffff or a.registries.stat().st_size>16*1024*1024 or a.raw.stat().st_size>1024*1024:raise ValueError('bounds')
with a.jar.open('rb') as f:actual=hashlib.file_digest(f,'sha256').hexdigest()
if actual!=a.expected_jar_sha.lower():raise ValueError('jar digest')
raw=a.registries.read_bytes();expected={v['protocol_id']:k for k,v in json.loads(raw)['minecraft:potion']['entries'].items()};rows={}
for line in a.raw.read_text().splitlines():
 if not line.startswith('VLCPOTION\t'):continue
 _,n,name,h=line.split('\t');n=int(n)
 if n not in expected or expected[n]!=name or n in rows or len(h)!=8:raise ValueError('identity')
 rows[n]=int(h,16)
if not rows or rows.keys()!=expected.keys():raise ValueError('incomplete potion registry')
encoded=b''.join(struct.pack('>II',k,rows[k]) for k in sorted(rows));digest=hashlib.sha256(b'VPH1\0'+bytes.fromhex(actual)+hashlib.sha256(raw).digest()+encoded).digest()
data=b'VPH1'+struct.pack('>II',a.protocol,len(rows))+digest+encoded;a.output.write_bytes(data);print(json.dumps({'rows':len(rows),'source_sha256':digest.hex(),'table_sha256':hashlib.sha256(data).hexdigest()},sort_keys=True))
