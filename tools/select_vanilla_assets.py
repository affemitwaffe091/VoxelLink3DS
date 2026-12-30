#!/usr/bin/env python3
"""Select only referenced local block assets for VoxelLink; never fetch or publish."""
import argparse,json,pathlib,re,zipfile
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('local_archive',type=pathlib.Path)
p.add_argument('state_projection',type=pathlib.Path)
p.add_argument('new_output_zip',type=pathlib.Path)
p.add_argument('--authorized',action='store_true',required=True)
a=p.parse_args()
if a.local_archive.stat().st_size>256*2**20 or a.state_projection.stat().st_size>2*2**20:raise SystemExit('input size limit')
safe=re.compile(r'^[a-z0-9._-]+(?:/[a-z0-9._-]+)*$')
def path(r,kind,ext='json'):
 ns,sep,rel=r.partition(':')
 if not sep:ns,rel='minecraft',ns
 if not safe.fullmatch(ns) or '/' in ns or ns in ('.','..') or not safe.fullmatch(rel) or any(x in ('.','..') for x in rel.split('/')):raise ValueError('unsafe resource')
 return f'assets/{ns}/{kind}/{rel}.{ext}'
rows=a.state_projection.read_text().splitlines()
if len(rows)>4097 or not rows or not rows[0].startswith('VMS1 '):raise SystemExit('invalid projection')
wanted={path(row.split()[1],'blockstates') for row in rows[1:]}
selected={};missing=set();todo=list(wanted)
def refs(obj,key):
 if isinstance(obj,dict):
  for k,v in obj.items():
   if k==key and isinstance(v,str):yield v
   else:yield from refs(v,key)
 elif isinstance(obj,list):
  for v in obj:yield from refs(v,key)
with zipfile.ZipFile(a.local_archive) as z:
 names={}
 allnames=z.infolist()
 prefix=''
 if not any(i.filename.startswith('assets/') for i in allnames):
  roots={i.filename.split('/')[0] for i in allnames if '/' in i.filename}
  if len(roots)==1:prefix=next(iter(roots))+'/'
 for item in allnames:
  if item.filename.startswith(prefix+'assets/'):
   name=item.filename[len(prefix):]
   if name in names:raise SystemExit('duplicate asset path')
   names[name]=item
 if len(names)>100000:raise SystemExit('asset count limit')
 total=0
 while todo:
  name=todo.pop()
  if name in selected or name in missing:continue
  if len(selected)+len(missing)>=8192:raise SystemExit('asset closure limit')
  info=names.get(name)
  if not info:missing.add(name);continue
  limit=128*1024 if name.endswith('.json') else 4*1024*1024
  if info.file_size>limit:raise SystemExit('entry size limit')
  with z.open(info) as f:data=f.read(limit+1)
  if len(data)!=info.file_size or len(data)>limit:raise SystemExit('entry read limit')
  total+=len(data)
  if total>64*2**20:raise SystemExit('selected asset byte limit')
  selected[name]=data
  if '/blockstates/' in name:
   obj=json.loads(data);todo.extend(path(r,'models') for r in refs(obj,'model'))
  elif '/models/' in name:
   obj=json.loads(data)
   if isinstance(obj.get('parent'),str):todo.append(path(obj['parent'],'models'))
   for tex in obj.get('textures',{}).values():
    if isinstance(tex,str) and not tex.startswith('#'):
     t=path(tex,'textures','png');todo.append(t)
     if t+'.mcmeta' in names:todo.append(t+'.mcmeta')
with zipfile.ZipFile(a.new_output_zip,'x',compression=zipfile.ZIP_DEFLATED) as out:
 for name,data in sorted(selected.items()):out.writestr(name,data)
print(f'selected {len(selected)} assets, {total} original bytes; {len(missing)} unresolved references (never fetched)')
