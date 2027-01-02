#!/usr/bin/env python3
"""Private explicit local resource overlay for subsequent VFT4 projection.
Never extracts paths, accesses network, copies audio/music, or reports pack activation.
"""
import argparse,hashlib,json,pathlib,re,struct,zipfile
def digest(path,kind,cap):
    if path.stat().st_size>cap:raise ValueError("archive size cap")
    h=hashlib.new(kind)
    with path.open('rb') as f:
        for b in iter(lambda:f.read(65536),b''):h.update(b)
    return h.hexdigest()
def valid_name(s):
    if len(s)>240 or s.startswith('/') or not re.fullmatch(r'[a-z0-9_./-]+',s):return False
    return all(v not in ('','.','..') for v in s.rstrip('/').split('/'))
def inert(s):
    return bool(re.fullmatch(r'assets/[a-z0-9_-]+/(textures/.+\.(png|png\.mcmeta)|(models|blockstates|items)/.+\.json)',s))
def index(z,pack):
    entries={}
    for info in z.infolist():
        name=info.filename
        if name in entries or not valid_name(name) or info.flag_bits&1 or (info.external_attr>>16)&0o170000==0o120000:raise ValueError("unsafe entry")
        if pack and (info.file_size>4*1024*1024 or info.compress_type not in (0,8)):raise ValueError("pack member bound")
        entries[name]=info
    if len(entries)>32768 or pack and sum(v.file_size for v in entries.values())>64*1024*1024:raise ValueError("entry aggregate bound")
    return entries
def validate(name,data):
    if name.endswith('.png'):
        if len(data)<33 or data[:8]!=b'\x89PNG\r\n\x1a\n' or data[12:16]!=b'IHDR':raise ValueError("PNG header")
        w,h=struct.unpack('>II',data[16:24])
        if not (0<w<=1024 and 0<h<=1024):raise ValueError("PNG dimensions")
    else:
        if len(data)>1024*1024 or not isinstance(json.loads(data),(dict,list)):raise ValueError("JSON shape")
def overlay(base,pack,output,base_hash,pack_hash,authorized):
    if not authorized or output.exists():raise ValueError("explicit permission and new output required")
    if digest(base,"sha256",512*1024*1024)!=base_hash or digest(pack,"sha1",16*1024*1024)!=pack_hash:raise ValueError("archive identity")
    replacements=set();held=[]
    with zipfile.ZipFile(base) as b,zipfile.ZipFile(pack) as p:
        bi=index(b,False);pi=index(p,True)
        if 'pack.mcmeta' not in pi:raise ValueError("pack metadata missing")
        validate('pack.mcmeta',p.read(pi['pack.mcmeta']))
        for name,info in pi.items():
            if name=='pack.mcmeta' or info.is_dir():continue
            if inert(name) and name in bi:
                validate(name,p.read(info));replacements.add(name)
            else:held.append(name)
        if not replacements:raise ValueError("no supported matched replacement")
        chosen={name for name,info in bi.items() if not info.is_dir() and inert(name)}
        if not chosen or sum(bi[n].file_size for n in chosen)>512*1024*1024 or any(bi[n].file_size>8*1024*1024 for n in chosen):raise ValueError("base inert assets bound")
        # No arbitrary archive paths or copied sounds. New private ZIP only.
        created=False
        try:
            with zipfile.ZipFile(output,'x',compression=zipfile.ZIP_DEFLATED) as out:
                created=True
                for name in sorted(chosen):
                    data=p.read(pi[name]) if name in replacements else b.read(bi[name])
                    out.writestr(name,data)
        except Exception:
            if created:output.unlink(missing_ok=True)
            raise
    return dict(replaced=len(replacements),held=len(held),complete=False,activation="not applied: projection/render validation required",sha256=digest(output,"sha256",512*1024*1024))
if __name__=='__main__':
    a=argparse.ArgumentParser()
    for arg in ('base','pack','output'):a.add_argument('--'+arg,type=pathlib.Path,required=True)
    a.add_argument('--base-sha256',required=True);a.add_argument('--pack-sha1',required=True);a.add_argument('--authorized',action='store_true',required=True)
    n=a.parse_args();print(json.dumps(overlay(n.base,n.pack,n.output,n.base_sha256,n.pack_sha1,n.authorized),sort_keys=True))
