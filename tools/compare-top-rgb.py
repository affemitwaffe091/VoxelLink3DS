#!/usr/bin/env python3
"""Compare exact 400x240 RGB24 captures after explicit top-screen crop."""
import pathlib,sys
if len(sys.argv)<3:raise SystemExit('usage: compare-top-rgb.py reference.rgb candidate.rgb ...')
a=pathlib.Path(sys.argv[1]).read_bytes();assert len(a)==400*240*3
for f in sys.argv[2:]:
 b=pathlib.Path(f).read_bytes();assert len(b)==len(a)
 q=[i//3 for i in range(0,len(a),3) if a[i:i+3]!=b[i:i+3]]
 near=0
 for i in q:
  x,y=i%400,i//400
  if any(b[i*3:i*3+3]==a[(j*400+k)*3:(j*400+k)*3+3] for j in range(max(y-1,0),min(y+2,240)) for k in range(max(x-1,0),min(x+2,400))):near+=1
 print(f,'matching',96000-len(q),'/96000','max component',max(abs(j-k) for j,k in zip(a,b)),'candidate equals near baseline color',near,'/',len(q))
