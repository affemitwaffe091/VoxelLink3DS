#!/usr/bin/env python3
"""Extract exact CSV payloads and VXLTRC1 records from bounded M6 archive."""
import pathlib,struct,sys,zlib
if len(sys.argv)!=3:raise SystemExit('usage: unpack-qa-bundle.py archive.bin output-prefix')
b=pathlib.Path(sys.argv[1]).read_bytes();assert len(b)<=32*1024*1024
at=0;tables=[bytearray(),bytearray()];headers=[None,None];raw=bytearray();summary=bytearray(b'run_ms,mode,core_tag,count,dropped,total_us,p50_us,p95_us,p99_us,max_us,worst1_low_fps,over33\n');records=0
while at<len(b):
 assert len(b)-at>=64,'partial record header'
 magic,run,flag,count,drop,tr,td,cr,cd,ss,ts,cs,fs,crc=struct.unpack_from('<8sQ12I',b,at);at+=64
 assert magic==b'VXLQA18\0' and flag in (0,1) and count<=65536 and fs==count*4 and ss<=1024 and ts<=512*1024+2048 and cs<=512*1024+2048
 n=ss+ts+cs+fs;assert n<=len(b)-at,'partial record';p=b[at:at+n];at+=n;assert zlib.crc32(p)==crc,'CRC mismatch';records+=1
 line=p[:ss];t=p[ss:ss+ts];c=p[ss+ts:ss+ts+cs];frames=p[ss+ts+cs:]
 if flag:
  assert line.endswith(b'\n') and line.count(b'\n')==1;f=line.rstrip(b'\n').split(b',');assert len(f)==12 and int(f[0])==run and int(f[3])==count and int(f[4])==drop
  mode=f[1];assert 0<len(mode)<=96 and all(33<=x<=126 and x!=44 for x in mode);summary+=line
  raw+=struct.pack('<8sQIIII96s',b'VXLTRC1\0',run,count,drop,zlib.crc32(frames),len(mode),mode)+frames
 else:assert not ss and not count and not drop
 for i,v,rows in ((0,t,tr),(1,c,cr)):
  if not v:assert rows==0;continue
  h,sep,body=v.partition(b'\n');assert sep and body.count(b'\n')==rows and body.endswith(b'\n')
  if headers[i] is None:headers[i]=h;tables[i]+=h+b'\n'
  else:assert headers[i]==h,'changing table schema'
  tables[i]+=body
 print('record',records,'run',run,'trace',count,'drops',drop,td,cd,'rows',tr,cr)
assert at==len(b) and records
for suffix,data in (('-summary.csv',summary),('-trace.bin',raw),('-telemetry.csv',tables[0]),('-coverage.csv',tables[1])):pathlib.Path(sys.argv[2]+suffix).write_bytes(data)
print('PASS bundle CRC and bounded exact extraction',records)
