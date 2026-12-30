#!/usr/bin/env python3
"""Validate complete VXLTRC1 CRC/record bounds and match native summary CSV."""
import collections,csv,pathlib,struct,sys,zlib
if len(sys.argv)!=3:raise SystemExit('usage: verify-trace-binary.py summary.csv trace.bin')
b=pathlib.Path(sys.argv[2]).read_bytes();at=0;groups={}
while at<len(b):
 assert len(b)-at>=128,'partial header'
 magic,run,count,dropped,crc,n,mode=struct.unpack_from('<8sQIIII96s',b,at);at+=128
 assert magic==b'VXLTRC1\0' and count<=65536 and 0<n<=96 and not any(mode[n:]),'bad header'
 name=mode[:n].decode('ascii');assert all(33<=ord(c)<=126 and c!=',' for c in name)
 size=count*4;assert len(b)-at>=size,'partial payload'
 data=b[at:at+size];at+=size;assert zlib.crc32(data)==crc,'payload CRC mismatch'
 key=(str(run),name);assert key not in groups,'duplicate trace identity'
 groups[key]=(sorted(struct.unpack('<%dI'%count,data)),dropped)
with open(sys.argv[1]) as f:
 for r in csv.DictReader(f):
  a,dropped=groups.pop((r['run_ms'],r['mode']));n=len(a)
  assert n==int(r['count']) and dropped==int(r['dropped']) and sum(a)==int(r['total_us'])
  if not n:
   assert all(int(r[k])==0 for k in ('total_us','p50_us','p95_us','p99_us','max_us','over33')) and float(r['worst1_low_fps'])==0;print(r['mode'],'UNMEASURED');continue
  assert a[-1]==int(r['max_us']) and sum(x>33333 for x in a)==int(r['over33'])
  assert all(a[(n*p+99)//100-1]==int(r[f'p{p}_us']) for p in (50,95,99));k=(n+99)//100
  assert abs(1e6*k/sum(a[-k:])-float(r['worst1_low_fps']))<.00051
  print(r['mode'],n,'submitted FPS',round(n*1e6/sum(a),3),'p99',r['p99_us'],'worst1%',r['worst1_low_fps'])
assert not groups,'raw records without summary'
print('PASS binary CRC, bounds, exact counts, sums, percentiles and worst1%')
