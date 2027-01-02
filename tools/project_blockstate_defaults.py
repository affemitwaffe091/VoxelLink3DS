#!/usr/bin/env python3
"""Exact factual default state IDs and independent optional state witness."""
import hashlib,json,pathlib,sys
source,out=map(pathlib.Path,sys.argv[1:3]);raw=source.read_bytes();assert hashlib.sha256(raw).hexdigest()=='0d77188e52156b52e77e90d706071add8d1873a6f3af673f73535eca1629f2c4'
blocks=json.loads(raw);rows=[];witness=[]
for name,block in blocks.items():
 states=block['states'];ids=sorted(s['id'] for s in states);assert ids==list(range(ids[0],ids[0]+len(ids)));defaults=[s['id'] for s in states if s.get('default')];assert len(defaults)==1;rows.append((ids[0],name,defaults[0]))
 for state in states:
  props=state.get('properties',{});assert len(props)<=7;witness.append((state['id'],name,int(bool(state.get('default'))),';'.join(k+'='+v for k,v in props.items())))
rows.sort();witness.sort();assert len(rows)==1311 and [r[0] for r in witness]==list(range(37840))
out.write_text('// Exact matching official factual default state IDs in increasing block state-range order.\n'+''.join(str(default)+', // '+name+'\n' for _,name,default in rows))
if len(sys.argv)>3:pathlib.Path(sys.argv[3]).write_text(''.join(f'{i}\t{name}\t{default}\t{props}\n' for i,name,default,props in witness))
