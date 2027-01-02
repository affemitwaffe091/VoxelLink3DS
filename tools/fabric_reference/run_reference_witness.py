#!/usr/bin/env python3
"""Run exact authorized dev-only private reference; no client or account involved.
Requires pre-existing verified matching Fabric installation, loopback-only,
separate reference world, eula previously accepted by owner. Normal stop only.
"""
import argparse,hashlib,json,pathlib,subprocess,time,zipfile,os
p=argparse.ArgumentParser();p.add_argument('reference',type=pathlib.Path);p.add_argument('build',type=pathlib.Path);p.add_argument('--next',action='store_true');a=p.parse_args();ref=a.reference.resolve();build=a.build.resolve();build.mkdir(parents=True,exist_ok=True);runtime=ref/('runtime-next' if a.next else 'runtime');props=dict(line.split('=',1) for line in (runtime/'server.properties').read_text().splitlines() if '=' in line and not line.startswith('#'));assert props['server-ip']=='127.0.0.1' and props['server-port']==('25590' if a.next else '25589') and props['online-mode']=='true' and props['level-name']==('reference-world-next' if a.next else 'reference-world');assert not (runtime/'ops.json').exists() or json.loads((runtime/'ops.json').read_text())==[]
# Verify actual outer installed Fabric API bytes and exact loader/intermediary
# ledger; the original server bundle remains linked, not duplicated.
ledger=json.loads((ref/'artifact-identities.json').read_text());known={pathlib.Path(row['file']).name:row for row in ledger}
def digest(path):
 h1=hashlib.sha1();h512=hashlib.sha512();n=0
 with path.open('rb') as f:
  while b:=f.read(65536):n+=len(b);h1.update(b);h512.update(b)
 return {'size':n,'sha1':h1.hexdigest(),'sha512':h512.hexdigest()}
def assert_exact(path,expected):
 actual=digest(path);assert all(actual[k]==expected[k] for k in ('size','sha1','sha512'))
for artifact in ledger:assert_exact(ref/artifact['file'],artifact)
api=runtime/'mods/fabric-api-0.116.19+1.21.1.jar';assert_exact(api,known[api.name]);loader=runtime/'libraries/net/fabricmc/fabric-loader/0.15.11/fabric-loader-0.15.11.jar';assert_exact(loader,known[loader.name]);assert digest(runtime/'server.jar')['sha1']=='59353fb40c36d304f2035d51e7d6e6baa98dc05c'
jar=build/('voxel-fixture-1.1.0.jar' if a.next else 'voxel-fixture-1.0.0.jar');assert jar.exists();link=runtime/'mods'/jar.name
if link.exists() or link.is_symlink():assert link.resolve()==jar
else:link.symlink_to(jar)
# No unrelated mods/credentials/server packs are allowed into this controlled test.
assert {x.name for x in (runtime/'mods').iterdir()}=={api.name,jar.name};assert not (runtime/'usercache.json').exists() or json.loads((runtime/'usercache.json').read_text())==[]
artifacts=[]
for path in (api,jar):
 with zipfile.ZipFile(path) as z:meta=json.loads(z.read('fabric.mod.json'))
 artifacts.append({'mod_id':meta['id'],'version':meta['version'],**digest(path)})
identity={'game_version':'1.21.1','protocol':767,'fabric_loader':'0.15.11','fabric_api':'0.116.19+1.21.1','artifacts':sorted(artifacts,key=lambda x:x['mod_id'])};identity_path=build/'identity.json';assert not identity_path.exists();identity_path.write_text(json.dumps(identity,indent=2)+'\n')
witness=build/'runtime-facts.json';assert not witness.exists() and not witness.with_suffix('.json.part').exists();log=build/'server.log';f=log.open('xb')
server=subprocess.Popen(['java','-Xms192m','-Xmx768m','-Dvoxellink.facts.output='+str(witness),'-jar','fabric-server-launch.jar','nogui'],cwd=runtime,stdin=subprocess.PIPE,stdout=f,stderr=subprocess.STDOUT);start=time.monotonic();ready=False
while server.poll() is None and time.monotonic()-start<100:
 if witness.exists():
  tail=log.read_bytes()[-20000:];ready=b'VOXELLINK_FACTS_WRITTEN ' in tail and (not a.next or (b'VOXELLINK_RECIPE_WIRE ' in tail and b'VOXELLINK_CHUNK_WIRE ' in tail))
  if ready:break
 time.sleep(.5)
if server.poll() is None:server.stdin.write(b'stop\n');server.stdin.flush()
try:ret=server.wait(timeout=45)
except subprocess.TimeoutExpired:print('Normal stop pending PID',server.pid);raise
f.close();print(log.read_text(errors='replace')[-6000:]);assert ready and ret==0;
if a.next:print('compatibility marker present',b'VOXELLINK_COMPATIBILITY_WITNESS ' in log.read_bytes())
print('actual witnessed facts',digest(witness),witness)
