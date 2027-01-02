#!/usr/bin/env python3
"""Build original fixture assets/JAR. Dev-only, exact local Fabric reference libs."""
import argparse,json,pathlib,subprocess,sys,zipfile,struct,zlib,hashlib
p=argparse.ArgumentParser();p.add_argument('reference',type=pathlib.Path);p.add_argument('output',type=pathlib.Path);a=p.parse_args();ref=a.reference.resolve();out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);classes=out/'classes';classes.mkdir(exist_ok=True)
symbols=json.loads((ref/'symbols.json').read_text());source=out/'Symbols.java';source.write_text('package voxellink.reference; final class Symbols {static String v(String key){return switch(key){\n'+''.join('case '+json.dumps(k)+' -> '+json.dumps(v)+';\n' for k,v in symbols.items())+'default -> throw new IllegalArgumentException(key);};}}\n');loader=ref/'artifacts/fabric-loader-0.15.11.jar';gson=ref/'runtime/libraries/com/google/code/gson/gson/2.10.1/gson-2.10.1.jar';subprocess.run(['javac','-J-Xmx128m','-proc:none','--release','21','-cp',str(loader)+':'+str(gson),'-d',str(classes),str(source),str(pathlib.Path(__file__).with_name('VoxelFixture.java'))],check=True)
jar=out/'voxel-fixture-1.0.0.jar';assert not jar.exists()
def chunk(tag,data):return struct.pack('>I',len(data))+tag+data+struct.pack('>I',zlib.crc32(tag+data))
def texture(kind):
 raw=b''.join(b'\0'+b''.join(bytes((40,156,182,255) if (x+y)%8<3 else (22,66,79,255)) if kind==0 else bytes((224,175,40,255) if 3<=x<13 and 3<=y<13 else (0,0,0,0)) for x in range(16)) for y in range(16));return b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',16,16,8,6,0,0,0))+chunk(b'IDAT',zlib.compress(raw))+chunk(b'IEND',b'')
files={};def_json=lambda name,x:files.__setitem__(name,json.dumps(x,separators=(',',':')).encode());def_json('fabric.mod.json',{'schemaVersion':1,'id':'voxel_fixture','version':'1.0.0','name':'VoxelLink original signal fixture','environment':'*','license':'MIT','entrypoints':{'main':['voxellink.reference.VoxelFixture']},'depends':{'fabricloader':'=0.15.11','fabric-api':'=0.116.19+1.21.1','minecraft':'=1.21.1','java':'>=21'}})
base='assets/voxel_fixture/';tex='voxel_fixture:block/signal_panel';variant_models={'bottom':'signal_panel','top':'signal_panel_top','double':'signal_panel_double'};def_json(base+'blockstates/signal_panel.json',{'variants':{f'type={kind},waterlogged={fluid}':{'model':'voxel_fixture:block/'+model} for kind,model in variant_models.items() for fluid in ('false','true')}})
# Independently authored exact slab cuboids, no copied vanilla model files.
for model,lo,hi in [('signal_panel',0,8),('signal_panel_top',8,16),('signal_panel_double',0,16)]:
 faces={d:{'texture':'#all'} for d in ('west','east','down','up','north','south')}
 for d in ('west','east','north','south'):faces[d]['cullface']=d
 if lo==0:faces['down']['cullface']='down'
 if hi==16:faces['up']['cullface']='up'
 def_json(base+'models/block/'+model+'.json',{'textures':{'all':tex},'elements':[{'from':[0,lo,0],'to':[16,hi,16],'faces':faces}]})
def_json(base+'models/item/signal_panel.json',{'parent':'voxel_fixture:block/signal_panel'});def_json(base+'models/item/signal_token.json',{'parent':'minecraft:item/generated','textures':{'layer0':'voxel_fixture:item/signal_token'}});files[base+'textures/block/signal_panel.png']=texture(0);files[base+'textures/item/signal_token.png']=texture(1);def_json(base+'lang/en_us.json',{'block.voxel_fixture.signal_panel':'Signal Panel','item.voxel_fixture.signal_token':'Signal Token'});def_json('data/minecraft/tags/block/mineable/pickaxe.json',{'replace':False,'values':['voxel_fixture:signal_panel']});def_json('data/minecraft/tags/block/needs_stone_tool.json',{'replace':False,'values':['voxel_fixture:signal_panel']});def_json('data/voxel_fixture/recipe/signal_token.json',{'type':'minecraft:crafting_shapeless','category':'misc','ingredients':[{'item':'minecraft:redstone'}],'result':{'id':'voxel_fixture:signal_token','count':1}})
for path in classes.rglob('*.class'):files[str(path.relative_to(classes))]=path.read_bytes()
with zipfile.ZipFile(jar,'w',zipfile.ZIP_DEFLATED) as z:
 for name,data in sorted(files.items()):i=zipfile.ZipInfo(name,(2027,1,1,0,0,0));i.compress_type=zipfile.ZIP_DEFLATED;z.writestr(i,data)
b=jar.read_bytes();print(jar,len(b),hashlib.sha1(b).hexdigest(),hashlib.sha512(b).hexdigest())
