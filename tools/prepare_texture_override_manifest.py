#!/usr/bin/env python3
"""Private explicit texture-only receipt. No copies, downloads or server approval."""
import argparse,pathlib,hashlib,struct
def receipt(base,candidate,pack,output,authorized):
    if not authorized or output.exists():raise ValueError("explicit owner permission/new output")
    if any(v.stat().st_size>32*1024*1024 for v in (base,candidate)) or pack.stat().st_size>16*1024*1024:raise ValueError("size")
    a,b=base.read_bytes(),candidate.read_bytes()
    if len(a)!=len(b) or len(a)<20 or a[:20]!=b[:20] or a[:4]!=b'VFT4' or struct.unpack_from('<I',a,4)[0]!=779:raise ValueError("VFT4 identity")
    count=struct.unpack_from('<I',a,16)[0];prefix=len(a)-1024*count
    if not 0<count<=3136 or prefix<20 or a[:prefix]!=b[:prefix]:raise ValueError("catalog structure changed")
    def alpha(p):return 2 if any(v not in (0,255) for v in p[3::4]) else 1 if 0 in p[3::4] else 0
    changed=0
    for i in range(count):
        x=a[prefix+i*1024:prefix+(i+1)*1024];y=b[prefix+i*1024:prefix+(i+1)*1024]
        if x!=y:
            if i==0 or alpha(x)!=alpha(y):raise ValueError("fallback or alpha semantics changed")
            changed+=1
    if not 0<changed<=128:raise ValueError("selected tile cap")
    with output.open('x') as out:out.write('VLO1 779 '+hashlib.sha1(pack.read_bytes()).hexdigest()+' '+hashlib.sha256(a).hexdigest()+' '+hashlib.sha256(b).hexdigest()+'\n')
    return changed
if __name__=='__main__':
    p=argparse.ArgumentParser()
    for arg in ('base','candidate','pack','output'):p.add_argument('--'+arg,type=pathlib.Path,required=True)
    p.add_argument('--authorized',action='store_true',required=True);a=p.parse_args()
    print(receipt(a.base,a.candidate,a.pack,a.output,a.authorized),'changed tiles, private receipt only; no server acceptance')
