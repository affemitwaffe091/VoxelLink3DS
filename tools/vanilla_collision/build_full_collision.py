#!/usr/bin/env python3
"""Deduplicate stable collision/selection observations, retaining reviewed legacy cases.

VCS2 contains numeric public API observations only, no game code or assets.
Unknown/context-sensitive shapes remain conservatively non-targetable and solid.
Passable offsets receive collision only, not a fictional selection shape.
"""
import argparse,collections,hashlib,json,pathlib,struct
from build_table import shape

def build(report_raw,raw,legacy,jar_digest,proto):
    report=json.loads(report_raw)
    expected={s['id']:name for name,block in report.items() for s in block['states']}
    if set(expected)!=set(range(len(expected))):raise ValueError('noncontiguous registry')
    if legacy[:4]!=b'VCS1' or struct.unpack_from('>I',legacy,4)[0]!=proto:raise ValueError('legacy version')
    rows={};pos=44
    for _ in range(struct.unpack_from('>I',legacy,8)[0]):
        i,friction,water,climb,c,s,pad=struct.unpack_from('>IffBBBB',legacy,pos)
        n=16+12*(c+s);rows[i]=legacy[pos+4:pos+n];pos+=n
    if pos!=len(legacy):raise ValueError('legacy size')
    known_legacy=set(rows);seen=set();stats=collections.Counter();reason=collections.Counter()
    for line in raw.decode().splitlines():
        kind=line.split('\t',1)[0].split()[-1] if line.split('\t',1)[0].split() else ''
        if kind not in ('STATIC_SHAPE','OFFSET_PASSABLE','SHAPE_SKIP'):continue
        fields=line.split(kind+'\t',1)[1].split('\t');i=int(fields[0]);name=fields[1]
        if i in seen or expected.get(i)!=name:raise ValueError('state identity')
        seen.add(i)
        if kind=='SHAPE_SKIP':stats['skipped']+=1;reason[fields[2]]+=1;continue
        f=float(fields[2]);w=float(fields[3]) if kind=='STATIC_SHAPE' else 0.
        if not .1<=f<=1 or not 0<=w<=1:raise ValueError('physical values')
        c=shape(fields[4]) if kind=='STATIC_SHAPE' else []
        s=shape(fields[5]) if kind=='STATIC_SHAPE' else []
        if c is None or s is None:
            stats['held_geometry']+=1;reason['unsupported_bounds:'+name]+=1;continue
        r=struct.pack('>ffBBBB',f,w,int(name=='minecraft:ladder'),len(c),len(s),0)+b''.join(struct.pack('>6H',*x) for x in c+s)
        if i in rows and rows[i]!=r:stats['updated_legacy']+=1
        rows[i]=r;stats['static' if kind=='STATIC_SHAPE' else 'offset_passable_nonselectable']+=1
    if seen!=set(expected):raise ValueError(f'coverage {len(seen)} != {len(expected)}')
    profiles=sorted(set(rows.values()));ids={r:i+1 for i,r in enumerate(profiles)}
    if len(profiles)>65535:raise ValueError('profile bound')
    body=struct.pack('>I',len(profiles))+b''.join(struct.pack('>H',ids[rows[i]] if i in rows else 0) for i in range(len(expected)))+b''.join(struct.pack('>I',i+1)+r for i,r in enumerate(profiles))
    digest=hashlib.sha256(b'VCS2\0'+bytes.fromhex(jar_digest)+hashlib.sha256(report_raw).digest()+hashlib.sha256(legacy).digest()+body).digest()
    table=b'VCS2'+struct.pack('>II',proto,len(expected))+digest+body
    return table,dict(stats,states=len(expected),bound=len(rows),unknown=len(expected)-len(rows),profiles=len(profiles),retained_legacy=len(known_legacy),bytes=len(table),source_sha256=digest.hex(),table_sha256=hashlib.sha256(table).hexdigest(),report_sha256=hashlib.sha256(report_raw).hexdigest(),jar_sha256=jar_digest,held_reasons=dict(reason))

def main():
    p=argparse.ArgumentParser();p.add_argument('--report',type=pathlib.Path,required=True);p.add_argument('--raw',type=pathlib.Path,required=True);p.add_argument('--legacy',type=pathlib.Path,required=True);p.add_argument('--jar',type=pathlib.Path,required=True);p.add_argument('--expected-jar-sha',required=True);p.add_argument('--expected-legacy-sha',required=True);p.add_argument('--output',type=pathlib.Path,required=True);p.add_argument('--protocol',type=int,default=779);a=p.parse_args()
    if a.report.stat().st_size>64*1024*1024 or a.raw.stat().st_size>16*1024*1024 or a.legacy.stat().st_size>2*1024*1024:p.error('input bounds')
    with a.jar.open('rb') as f:actual=hashlib.file_digest(f,'sha256').hexdigest()
    legacy=a.legacy.read_bytes()
    if actual!=a.expected_jar_sha or hashlib.sha256(legacy).hexdigest()!=a.expected_legacy_sha:p.error('source digest')
    table,receipt=build(a.report.read_bytes(),a.raw.read_bytes(),legacy,actual,a.protocol)
    a.output.write_bytes(table);print(json.dumps(receipt,sort_keys=True))
if __name__=='__main__':main()
