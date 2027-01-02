#!/usr/bin/env python3
"""Independently project the exact binary compatibility digests from observed facts and audited archive identities."""
import hashlib,json,pathlib,struct,sys
r=json.load(open(sys.argv[1]));i=json.load(open(sys.argv[2]));assert r['game']==i['game_version']=='1.21.1' and i['protocol']==767 and r['loader']==i['fabric_loader'] and r['api']==i['fabric_api']
def var(n):
 assert 0<=n<=0x7fffffff;b=bytearray()
 while n>127:b.append((n&127)|128);n>>=7
 b.append(n);return b
def text(s):
 b=s.encode('ascii');assert 0<len(b)<=192 and all(33<=c<=126 for c in b);return var(len(b))+b
a=bytearray(b'VL-FABRIC-IDENTITY-1\0')+struct.pack('>I',767)+text(i['game_version'])+text(i['fabric_loader'])+text(i['fabric_api']);artifacts=sorted(i['artifacts'],key=lambda x:x['mod_id']);a+=var(len(artifacts))
for row in artifacts:a+=text(row['mod_id'])+text(row['version'])+struct.pack('>I',row['size'])+bytes.fromhex(row['sha1'])+bytes.fromhex(row['sha512'])
b=bytearray(b'VL-FABRIC-BLOCKSTATES-1\0');blocks=sorted(r['blocks'],key=lambda x:x['name']);b+=var(len(blocks))
for block in blocks:
 b+=text(block['name']);states=block['states'];defaults=[idx for idx,x in enumerate(states) if x['raw']==block['default_raw']];assert len(defaults)==1;b+=var(defaults[0])+var(len(states))
 for st in states:
  rows=sorted((p['name'],val) for p,val in zip(block['properties'],st['values']));b+=var(len(rows))
  for key,val in rows:b+=text(key)+text(val)
print('artifact',hashlib.sha256(a).hexdigest());print('blockstate',hashlib.sha256(b).hexdigest())
