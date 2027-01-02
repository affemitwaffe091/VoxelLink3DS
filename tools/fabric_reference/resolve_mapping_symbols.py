#!/usr/bin/env python3
"""Resolve exact official names to Fabric intermediary 1.21.1 symbols.
Development reference only. No game code copied; uses factual symbol names.
"""
import argparse,pathlib,re,zipfile,json
p=argparse.ArgumentParser();p.add_argument('official');p.add_argument('intermediary');p.add_argument('symbols');a=p.parse_args()
classes={};members={};cur=None
for l in pathlib.Path(a.official).read_text().splitlines():
 if not l.startswith((' ','#')) and l.endswith(':') and ' -> ' in l:
  cur,obf=l[:-1].split(' -> ');classes[cur]=obf.replace('.','/');members[cur]=[]
 elif l.startswith(' ') and cur and ' -> ' in l:members[cur].append(l.strip())
primitive={'void':'V','boolean':'Z','byte':'B','char':'C','short':'S','int':'I','long':'J','float':'F','double':'D'}
def desc(t):
 if t.endswith('[]'):return '['+desc(t[:-2]);return
 return primitive.get(t) or 'L'+classes.get(t,t.replace('.','/'))+';'
with zipfile.ZipFile(a.intermediary) as z:lines=z.read('mappings/mappings.tiny').decode().splitlines()
assert lines[0]=='tiny\t2\t0\tofficial\tintermediary';cm={};mm={};owner=None
for l in lines[1:]:
 x=l.split('\t')
 if x[0]=='c':owner=x[1];cm[owner]=x[2]
 elif len(x)==5 and x[0]=='' and x[1] in ('m','f'):mm[(owner,x[1],x[2],x[3])]=x[4]
symbols=json.loads(pathlib.Path(a.symbols).read_text());result={}
for label,query in symbols.items():
 if isinstance(query,str):result[label]=cm[classes[query]].replace('/','.');continue
 cl,name,*args=query;owner=classes[cl];found=[]
 for l in members[cl]:
  left,obf=l.split(' -> ');left=re.sub(r'^\d+:\d+:','',left);left=re.sub(r':\d+(?::\d+)?$','',left)
  typ,signature=left.split(' ',1)
  if signature==name and not args:found.append(mm[(owner,'f',desc(typ),obf)])
  elif signature.startswith(name+'(') and args:
   params=signature[signature.index('(')+1:-1].split(',') if not signature.endswith('()') else []
   if params==args[0]:
    key=(owner,'m','('+''.join(desc(t) for t in params)+')'+desc(typ),obf)
    if key in mm:found.append(mm[key]) # inherited synthetic bridges may have no independent mapping
 assert len(set(found))==1,(label,query,found);result[label]=found[0]
print(json.dumps(result,indent=2,sort_keys=True))
