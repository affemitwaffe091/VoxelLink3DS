#!/usr/bin/env python3
"""Exact local state hardness observations projected to ordinary bare-hand ticks."""
import argparse,hashlib,json,math,pathlib,struct
from build_table import reviewed

def build(report,raw,proto,jar_digest):
    expected=reviewed(json.loads(report));seen=set();rows={}
    for line in raw.decode().splitlines():
        if 'VLCTICKS\t' not in line:continue
        fields=line.split('VLCTICKS\t',1)[1].split('\t')
        if len(fields)!=4:raise ValueError('record')
        state=int(fields[0]);name=fields[1];hardness=float(fields[2]);requires=fields[3]
        if state not in expected or expected[state]!=name or state in seen or requires not in ('true','false') or not math.isfinite(hardness):raise ValueError('state identity/hardness')
        seen.add(state)
        # Ordinary bare hand progress 1 / hardness / (30 if suitable, else 100).
        # Do not approximate unbreakable/air/fluid/instant-break as held mining.
        if hardness<=0:continue
        ticks=math.ceil(hardness*(100 if requires=='true' else 30))
        if 1<=ticks<=12000:rows[state]=ticks
    if seen!=set(expected):raise ValueError('incomplete observed states')
    encoded=b''.join(struct.pack('>II',state,rows[state]) for state in sorted(rows))
    digest=hashlib.sha256(b'VMI1\0'+bytes.fromhex(jar_digest)+hashlib.sha256(report).digest()+encoded).digest()
    table=b'VMI1'+struct.pack('>II',proto,len(rows))+digest+encoded
    return table,{'reviewed':len(seen),'supported':len(rows),'source_sha256':digest.hex(),'table_sha256':hashlib.sha256(table).hexdigest(),'bytes':len(table)}
def main():
    a=argparse.ArgumentParser();a.add_argument('--report',type=pathlib.Path,required=True);a.add_argument('--raw',type=pathlib.Path,required=True);a.add_argument('--jar',type=pathlib.Path,required=True);a.add_argument('--expected-jar-sha',required=True);a.add_argument('--output',type=pathlib.Path,required=True);a.add_argument('--protocol',type=int,required=True);p=a.parse_args()
    if not 1<=p.protocol<=0x7fffffff or p.report.stat().st_size>64*1024*1024 or p.raw.stat().st_size>16*1024*1024:a.error('input bounds')
    with p.jar.open('rb') as f:actual=hashlib.file_digest(f,'sha256').hexdigest()
    if actual!=p.expected_jar_sha.lower():a.error('jar digest')
    data,receipt=build(p.report.read_bytes(),p.raw.read_bytes(),p.protocol,actual);p.output.write_bytes(data);print(json.dumps(receipt,sort_keys=True))
if __name__=='__main__':main()
