#!/usr/bin/env python3
"""Generate local numerical stack-limit metadata from an authorized vanilla report."""
import argparse, hashlib, json, pathlib, re, struct

def bounded_read(path,maximum):
    if path.stat().st_size>maximum:raise ValueError(f'oversized report: {path.name}')
    data=path.read_bytes()
    if len(data)>maximum:raise ValueError('oversized report')
    return data

def convert(root,protocol):
    raw=bounded_read(root/'registries.json',16*1024*1024)
    entries=json.loads(raw)['minecraft:item']['entries']
    if not isinstance(entries,dict) or not 1<=len(entries)<=65536:raise ValueError('registry count')
    source=hashlib.sha256();source.update(b'registries.json\0'+hashlib.sha256(raw).digest())
    rows=[];ids=set();missing=0
    for name,value in sorted(entries.items()):
        if not re.fullmatch(r'[a-z0-9_]+:[a-z0-9_./-]+',name) or '..' in name or name.endswith('/'):raise ValueError('invalid identifier')
        namespace,item=name.split(':',1)
        if item.startswith('/') or '//' in item:raise ValueError('invalid item path')
        item_id=value['protocol_id']
        if type(item_id) is not int or not 0<=item_id<=0x7fffffff or item_id in ids:raise ValueError('invalid or duplicate item id')
        ids.add(item_id)
        path=root/namespace/'components'/'item'/(item+'.json')
        source.update(name.encode()+b'\0')
        if not path.is_file():
            source.update(b'missing\0');missing+=1;continue
        if not path.resolve().is_relative_to(root.resolve()):raise ValueError('report outside root')
        data=bounded_read(path,1024*1024);source.update(hashlib.sha256(data).digest())
        limit=json.loads(data).get('components',{}).get('minecraft:max_stack_size')
        if limit is None:missing+=1;continue
        if type(limit) is not int or not 1<=limit<=65535:raise ValueError('invalid stack limit')
        rows.append((item_id,limit))
    if not rows:raise ValueError('no known stack limits')
    digest=source.digest()
    table=b'VSL1'+struct.pack('>II',protocol,len(rows))+digest+b''.join(struct.pack('>IH',*r) for r in sorted(rows))
    return table,{'protocol':protocol,'known':len(rows),'unknown':missing,'registry_sha256':hashlib.sha256(raw).hexdigest(),
                  'source_sha256':digest.hex(),'table_sha256':hashlib.sha256(table).hexdigest()}
def main():
    a=argparse.ArgumentParser()
    a.add_argument('--reports',type=pathlib.Path,required=True)
    a.add_argument('--protocol',type=int,required=True)
    a.add_argument('--output',type=pathlib.Path,required=True)
    p=a.parse_args()
    if not 1<=p.protocol<=0x7fffffff:a.error('invalid protocol')
    table,receipt=convert(p.reports,p.protocol)
    p.output.write_bytes(table)
    print(json.dumps(receipt,sort_keys=True))
if __name__=='__main__':main()
