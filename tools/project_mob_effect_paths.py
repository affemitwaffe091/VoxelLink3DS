#!/usr/bin/env python3
"""Factual exact registry/name table from the matching local server report."""
import hashlib,json,pathlib,sys
source,out=map(pathlib.Path,sys.argv[1:]);raw=source.read_bytes();assert hashlib.sha256(raw).hexdigest()=='de18f1950162ddd3546d9d0e1b6adf9160b471f70773b196a3a632c7ed88c8d3'
entries=json.loads(raw)['minecraft:mob_effect']['entries'];rows=sorted((r['protocol_id'],k) for k,r in entries.items());assert len(rows)==41 and [i for i,k in rows]==list(range(41));assert all(k.startswith('minecraft:') and k[10:].replace('_','').isalnum() and k.lower()==k for _,k in rows)
out.write_text('// Exact matching official factual mob_effect registry 779/778. No pixels.\n'+''.join('{'+str(i)+',"'+k+'"},\n' for i,k in rows))
