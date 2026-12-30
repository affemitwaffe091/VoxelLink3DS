#!/usr/bin/env python3
import json,pathlib,sys
sys.dont_write_bytecode=True
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]/'tools'/'vanilla_collision'))
from build_table import build
report=json.dumps({'minecraft:air':{'states':[{'id':0}]},'minecraft:stone':{'states':[{'id':1}]}}).encode()
raw=b'VLCSTATE\t0\tminecraft:air\t0.6\t0\t\t\nVLCSTATE\t1\tminecraft:stone\t0.6\t0\t0,0,0,1,1,1\t0,0,0,1,1,1\n'
table,r=build(report,raw,779,'aa'*32);assert r['reviewed']==2 and r['supported']==2 and len(table)==100
bad=raw.replace(b'1,1,1\t',b'2,1,1\t')
table,r=build(report,bad,779,'aa'*32);assert r['held']==1 and r['supported']==1
for bad in (raw.replace(b'minecraft:stone',b'minecraft:dirt'),raw.splitlines()[0]):
    try:build(report,bad,779,'aa'*32)
    except ValueError:pass
    else:raise AssertionError('identity or completeness accepted')
print('PASS reviewed shape generator identity, completeness and conservative unsupported bounds')
