#!/usr/bin/env python3
"""Temporary exact dev-only probe. Existing matching reference world only,
no account login, no owner world duplication, no stale module after stop."""
import argparse,hashlib,json,pathlib,re,subprocess,time,zipfile,socket
p=argparse.ArgumentParser();p.add_argument('reference',type=pathlib.Path);p.add_argument('fixture',type=pathlib.Path);p.add_argument('output',type=pathlib.Path);p.add_argument('--x',type=int,default=-1);p.add_argument('--z',type=int,default=0);p.add_argument('--radius',type=int,default=4);a=p.parse_args();ref=a.reference.resolve();fixture=a.fixture.resolve();out=a.output.resolve();assert not out.exists() and 0<=a.radius<=5;out.mkdir(parents=True);runtime=ref/'runtime-next';props=dict(line.split('=',1) for line in (runtime/'server.properties').read_text().splitlines() if '=' in line and not line.startswith('#'));assert props['server-ip']=='127.0.0.1' and props['server-port']=='25590' and props['online-mode']=='true' and props['level-name']=='reference-world-next' and props['level-seed']=='624313';assert not (runtime/'ops.json').exists() or json.loads((runtime/'ops.json').read_text())==[]
with socket.socket() as sock:sock.settimeout(.5);assert sock.connect_ex(('127.0.0.1',25590))!=0
assert fixture.name=='voxel-fixture-1.1.0.jar' and hashlib.sha1(fixture.read_bytes()).hexdigest()=='76b53d3b323dabdd708f2af60bcc60238451b6b3';assert {x.name for x in (runtime/'mods').iterdir()}=={'fabric-api-0.116.19+1.21.1.jar',fixture.name};assert (runtime/'mods'/fixture.name).resolve()==fixture
symbols=json.loads((ref/'symbols-region.json').read_text());source=pathlib.Path(__file__).with_name('RegionChunkProbe.java.in').read_text();source=re.sub(r'@([A-Z_]+)@',lambda m:symbols[m.group(1)].replace('$','.') if symbols[m.group(1)].startswith('net.minecraft.') else symbols[m.group(1)],source);src=out/'RegionChunkProbe.java';src.write_text(source);classes=out/'classes';classes.mkdir();prior=ref/'runtime';jars=[fixture,ref/'artifacts/fabric-loader-0.15.11.jar',prior/'.fabric/remappedJars/minecraft-1.21.1-0.15.11/server-intermediary.jar'];jars.extend(sorted((prior/'libraries').rglob('*.jar')));jars.extend(sorted((prior/'.fabric/processedMods').glob('*.jar')));subprocess.run(['javac','-J-Xmx128m','-proc:none','--release','21','-cp',':'.join(map(str,jars)),'-d',str(classes),str(src)],check=True)
jar=out/'voxellink-chunk-probe.jar';meta={'schemaVersion':1,'id':'voxellink_chunk_probe','version':'1.0.0','name':'VoxelLink local chunk codec witness','environment':'server','license':'MIT','entrypoints':{'main':['voxellink.reference.RegionChunkProbe']},'depends':{'fabric-api':'=0.116.19+1.21.1','voxel_fixture':'=1.1.0','minecraft':'=1.21.1'}}
with zipfile.ZipFile(jar,'w',zipfile.ZIP_DEFLATED) as z:
 z.writestr('fabric.mod.json',json.dumps(meta));
 for x in classes.rglob('*.class'):z.writestr(str(x.relative_to(classes)),x.read_bytes())
link=runtime/'mods'/jar.name;assert not link.exists() and not link.is_symlink();link.symlink_to(jar);log=out/'server.log';f=log.open('xb');server=None
try:
 server=subprocess.Popen(['java','-Xms192m','-Xmx768m','-Dvoxellink.chunk.output='+str(out),f'-Dvoxellink.chunk.centerX={a.x}',f'-Dvoxellink.chunk.centerZ={a.z}',f'-Dvoxellink.chunk.radius={a.radius}','-jar','fabric-server-launch.jar','nogui'],cwd=runtime,stdin=subprocess.PIPE,stdout=f,stderr=subprocess.STDOUT);start=time.monotonic();ready=False
 while server.poll() is None and time.monotonic()-start<90:
  if (out/'runtime-region-767.json').exists() and b'VOXELLINK_REGION_WIRE ' in log.read_bytes()[-20000:]:ready=True;break
  time.sleep(.5)
 if server.poll() is None:server.stdin.write(b'stop\n');server.stdin.flush()
 ret=server.wait(timeout=45);f.close();print(log.read_text(errors='replace')[-2200:]);assert ready and ret==0;manifest=json.loads((out/'runtime-region-767.json').read_text());print('Actual region loaded',len(manifest['chunks']),'missing',len(manifest['missing']),'center',a.x,a.z,'manifest',out/'runtime-region-767.json');assert not manifest['missing']
finally:
 if server is None or server.poll() is not None:
  assert link.is_symlink() and link.resolve()==jar;link.unlink()
 else:print('Normal stop pending, retain exact temporary symlink for active process',server.pid)
 if not f.closed:f.close()
