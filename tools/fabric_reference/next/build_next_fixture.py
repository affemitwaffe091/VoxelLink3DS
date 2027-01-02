#!/usr/bin/env python3
"""Build separate original 1.1 fixture, never modify the witnessed 1.0 JAR."""
import argparse,hashlib,json,pathlib,re,struct,subprocess,zipfile,zlib
p=argparse.ArgumentParser();p.add_argument('reference',type=pathlib.Path);p.add_argument('original',type=pathlib.Path);p.add_argument('output',type=pathlib.Path);a=p.parse_args();ref=a.reference.resolve();original=a.original.resolve();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);classes=out/'classes';classes.mkdir(exist_ok=True);base=pathlib.Path(__file__).parent
assert original.name=='voxel-fixture-1.0.0.jar';symbols=json.loads((ref/'symbols-next.json').read_text());generated=out/'generated';generated.mkdir(exist_ok=True)
# Preserve the original fixture/reporter source and exact original archive.
# Only this separately generated next-source reporter adds the explicit custom
# switch behavioral boundary: shape facts remain observed, custom flag set.
source=(base.parent/'VoxelFixture.java').read_text();source=source.replace('!n.startsWith("voxel_fixture:")||collision==null','!n.equals("voxel_fixture:signal_panel")||collision==null').replace('interaction=0;if((Boolean)call(state','interaction=name.equals("voxel_fixture:signal_switch")?1:0;if((Boolean)call(state').replace('n.equals("voxel_fixture:signal_panel")?2:n.equals("voxel_fixture:signal_token")?0:-1','(n.equals("voxel_fixture:signal_panel")||n.equals("voxel_fixture:signal_switch"))?2:n.equals("voxel_fixture:signal_token")?0:-1');(generated/'VoxelFixture.java').write_text(source)
(generated/'Symbols.java').write_text('package voxellink.reference; final class Symbols {static String v(String key){return switch(key){\n'+''.join('case '+json.dumps(k)+' -> '+json.dumps(v)+';\n' for k,v in symbols.items())+'default -> throw new IllegalArgumentException(key);};}}\n')
for template in base.glob('*.java.in'):
 text=template.read_text();text=re.sub(r'@([A-Z_]+)@',lambda m:symbols[m.group(1)].replace('$','.') if symbols[m.group(1)].startswith('net.minecraft.') else symbols[m.group(1)],text);(generated/template.name.removesuffix('.in')).write_text(text)
# All compile-only inputs come from the already installed exact reference.
runtime=ref/'runtime';jars=[ref/'artifacts/fabric-loader-0.15.11.jar',runtime/'.fabric/remappedJars/minecraft-1.21.1-0.15.11/server-intermediary.jar'];jars.extend(sorted((runtime/'libraries').rglob('*.jar')));jars.extend(sorted((runtime/'.fabric/processedMods').glob('*.jar')));assert all(x.exists() for x in jars);subprocess.run(['javac','-J-Xmx192m','-proc:none','--release','21','-cp',':'.join(map(str,jars)),'-d',str(classes),*map(str,sorted(generated.glob('*.java')))],check=True)
files={}
with zipfile.ZipFile(original) as src:
 for name in src.namelist():
  if not name.endswith('.class'):files[name]=src.read(name)
meta=json.loads(files['fabric.mod.json']);assert meta['id']=='voxel_fixture' and meta['version']=='1.0.0';meta['version']='1.1.0';meta['entrypoints']={'main':['voxellink.reference.NextFixture']};meta['name']='VoxelLink original signal fixture + switch';files['fabric.mod.json']=json.dumps(meta,separators=(',',':')).encode()
def add(name,value):files[name]=json.dumps(value,separators=(',',':')).encode()
def chunk(tag,data):return struct.pack('>I',len(data))+tag+data+struct.pack('>I',zlib.crc32(tag+data))
def texture(powered):
 primary=(250,166,35,255) if powered else (35,123,154,255);dark=(40,48,53,255);raw=b''.join(b'\0'+b''.join(bytes(primary if 4<=x<12 and 4<=y<12 else dark) for x in range(16)) for y in range(16));return b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',16,16,8,6,0,0,0))+chunk(b'IDAT',zlib.compress(raw))+chunk(b'IEND',b'')
root='assets/voxel_fixture/';bounds={'north':([0,2,0],[16,14,4]),'south':([0,2,12],[16,14,16]),'west':([0,2,0],[4,14,16]),'east':([12,2,0],[16,14,16])};variants={}
for facing,(lo,hi) in bounds.items():
 for powered in ('false','true'):
  model=f'signal_switch_{facing}_{powered}';variants[f'facing={facing},powered={powered}']={'model':'voxel_fixture:block/'+model};faces={d:{'texture':'#all'} for d in ('west','east','down','up','north','south')}
  for i,d in enumerate(faces):
   if (hi[i//2]==16 if i%2 else lo[i//2]==0):faces[d]['cullface']=d
  add(root+'models/block/'+model+'.json',{'textures':{'all':'voxel_fixture:block/signal_switch_'+powered},'elements':[{'from':lo,'to':hi,'faces':faces}]})
add(root+'blockstates/signal_switch.json',{'variants':variants});add(root+'models/item/signal_switch.json',{'parent':'voxel_fixture:block/signal_switch_north_false'});files[root+'textures/block/signal_switch_false.png']=texture(False);files[root+'textures/block/signal_switch_true.png']=texture(True);lang=json.loads(files[root+'lang/en_us.json']);lang['block.voxel_fixture.signal_switch']='Signal Switch';add(root+'lang/en_us.json',lang);tag=json.loads(files['data/minecraft/tags/block/mineable/pickaxe.json']);tag['values'].append('voxel_fixture:signal_switch');add('data/minecraft/tags/block/mineable/pickaxe.json',tag);add('data/voxel_fixture/recipe/signal_switch.json',{'type':'minecraft:crafting_shapeless','category':'misc','ingredients':[{'item':'voxel_fixture:signal_panel'},{'item':'minecraft:redstone'}],'result':{'id':'voxel_fixture:signal_switch','count':1}})
for path in classes.rglob('*.class'):files[str(path.relative_to(classes))]=path.read_bytes()
jar=out/'voxel-fixture-1.1.0.jar';assert not jar.exists()
with zipfile.ZipFile(jar,'w',zipfile.ZIP_DEFLATED) as z:
 for name,data in sorted(files.items()):i=zipfile.ZipInfo(name,(2027,1,1,0,0,0));i.compress_type=zipfile.ZIP_DEFLATED;z.writestr(i,data)
b=jar.read_bytes();print(jar,len(b),hashlib.sha1(b).hexdigest(),hashlib.sha512(b).hexdigest())
