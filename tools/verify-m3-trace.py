#!/usr/bin/env python3
"""Independently verify bounded native interval summary against raw receipts."""
import collections, csv, sys
if len(sys.argv)!=3:
    raise SystemExit('usage: verify-m3-trace.py summary.csv raw.csv')
with open(sys.argv[1]) as f: rows=list(csv.DictReader(f))
raw=collections.defaultdict(list)
with open(sys.argv[2]) as f:
    for r in csv.DictReader(f):
        raw[(r['run_ms'],r['mode'])].append(int(r['interval_us']))
for r in rows:
    a=sorted(raw.pop((r['run_ms'],r['mode']),[])); n=len(a)
    if n==0:
        assert all(int(r[k])==0 for k in ('count','total_us','p50_us','p95_us','p99_us','max_us','over33')) and float(r['worst1_low_fps'])==0
        print(r['mode'],'UNMEASURED: zero submitted intervals')
        continue
    assert n==int(r['count']) and sum(a)==int(r['total_us']) and a[-1]==int(r['max_us'])
    assert all(a[(n*p+99)//100-1]==int(r['p%d_us'%p]) for p in (50,95,99))
    assert sum(x>33333 for x in a)==int(r['over33'])
    k=(n+99)//100
    assert abs(1e6*k/sum(a[-k:])-float(r['worst1_low_fps']))<.00051
    print(r['mode'], n, 'equivalent submitted FPS', round(n*1e6/sum(a),3), 'p99 us',r['p99_us'],'worst1%',r['worst1_low_fps'])
assert not raw
print('PASS: all raw counts, sums, percentiles, max, >33.333ms and worst1% means match; no physical LCD inference')
