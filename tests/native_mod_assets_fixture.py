#!/usr/bin/env python3
"""Neutral data-only package; no proprietary game assets or executable Java."""
import zipfile,zlib,struct,json,pathlib,sys
p=pathlib.Path(sys.argv[1]);p.mkdir(parents=True,exist_ok=True)
def png(size):
 def chunk(tag,data):return struct.pack('>I',len(data))+tag+data+struct.pack('>I',zlib.crc32(tag+data))
 raw=b''.join(b'\0'+bytes((20,140,80,255))*size for _ in range(size))
 return b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',size,size,8,6,0,0,0))+chunk(b'IDAT',zlib.compress(raw))+chunk(b'IEND',b'')
with zipfile.ZipFile(p/'fixture.jar','w',zipfile.ZIP_DEFLATED) as z:
 def add(path,data):z.writestr('assets/demo/'+path,json.dumps(data) if isinstance(data,dict) else data)
 z.writestr('fabric.mod.json',json.dumps({'schemaVersion':1,'id':'demo','version':'1.0','name':'Neutral test'}));z.writestr('com/Demo.class',b'not executable, never read')
 add('textures/block/green.png',png(16));add('textures/block/large.png',png(32));add('textures/block/animated.png',png(16));add('textures/block/animated.png.mcmeta',{'animation':{}})
 add('models/block/cube.json',{'parent':'minecraft:block/cube_all','textures':{'all':'demo:block/green'}})
 add('models/block/slab.json',{'textures':{'all':'demo:block/large'},'elements':[{'from':[0,0,0],'to':[16,8,16],'faces':{'west':{'texture':'#all','cullface':'west'},'up':{'texture':'#all'}}}]})
 add('models/block/rotated.json',{'elements':[{'from':[0,0,0],'to':[16,16,16],'rotation':{'axis':'y','angle':45},'faces':{'west':{'texture':'demo:block/green'}}}]})
 add('blockstates/block.json',{'variants':{'shape=cube':{'model':'demo:block/cube'},'shape=slab':{'model':'demo:block/slab'},'shape=rotated':{'model':'demo:block/rotated'},'shape=weighted':[{'model':'demo:block/cube'},{'model':'demo:block/slab'}]}})
with zipfile.ZipFile(p/'bad.jar','w') as z:z.writestr('assets/demo/textures/../escape.png',png(16))
# Additional independent cardinal rotations and UV lock. The old fixture is
# unchanged, preserving legacy unsupported arbitrary-element/weighted tests.
with zipfile.ZipFile(p/'fixture.jar') as original,zipfile.ZipFile(p/'cardinal.jar','w',zipfile.ZIP_DEFLATED) as z:
 for path in original.namelist():
  data=original.read(path)
  if path=='assets/demo/blockstates/block.json':
   doc=json.loads(data);doc['variants'].update({'shape=vertical':{'model':'demo:block/slab','x':90},'shape=vertical_lock':{'model':'demo:block/slab','x':90,'uvlock':True},'shape=cube_east':{'model':'demo:block/cube','y':90},'shape=face_rotation':{'model':'demo:block/face_rotation'}});data=json.dumps(doc).encode()
  z.writestr(path,data)
  if path=='assets/demo/models/block/slab.json':
   doc=json.loads(data);doc['elements'][0]['faces']['up']['rotation']=90;z.writestr('assets/demo/models/block/face_rotation.json',json.dumps(doc))

# Complete bounded multipart and weighted fixtures, independent neutral data.
with zipfile.ZipFile(p/'cardinal.jar') as original,zipfile.ZipFile(p/'advanced.jar','w',zipfile.ZIP_DEFLATED) as z:
 for path in original.namelist():
  data=original.read(path)
  if path=='assets/demo/blockstates/block.json':
   doc=json.loads(data);doc['variants']['shape=weighted']=[{'model':'demo:block/cube','weight':1},{'model':'demo:block/slab','weight':3}];data=json.dumps(doc).encode()
  z.writestr(path,data)
 def add(name,obj):z.writestr('assets/demo/blockstates/'+name+'.json',json.dumps(obj))
 add('multipart',{'multipart':[{'apply':{'model':'demo:block/slab'}},{'when':{'OR':[{'north':'true'},{'AND':[{'east':'true'},{'kind':'red|green'}]}]},'apply':{'model':'demo:block/slab','x':90,'uvlock':True}},{'when':{'kind':'!red|green'},'apply':[{'model':'demo:block/slab','y':90,'weight':3},{'model':'demo:block/face_rotation','weight':1}]}]})
 add('malformed',{'multipart':[{'apply':{'model':'demo:block/slab'}},{'when':{'OR':[]},'apply':{'model':'demo:block/slab'}}]})
 add('mixed_condition',{'multipart':[{'when':{'OR':[{'kind':'red'}],'north':'true'},'apply':{'model':'demo:block/slab'}}]})
 add('ambiguous',{'variants':{'a=true':[{'model':'demo:block/cube'}],'b=true':{'model':'demo:block/slab'}}})

# Exact fractional/rotated/flat/overhang model records (original neutral JSON).
with zipfile.ZipFile(p/'fixture.jar') as original,zipfile.ZipFile(p/'precise.jar','w',zipfile.ZIP_DEFLATED) as z:
 for path in original.namelist():z.writestr(path,original.read(path))
 def model(name,element,rotation=None):
  if rotation is not None:element['rotation']=rotation
  z.writestr('assets/demo/models/block/'+name+'.json',json.dumps({'elements':[element]}))
  z.writestr('assets/demo/blockstates/'+name+'.json',json.dumps({'variants':{'':{'model':'demo:block/'+name}}}))
 model('fractional',{'from':[1.5,2.25,3],'to':[14.5,13.75,12.5],'shade':False,'faces':{'north':{'texture':'demo:block/green','uv':[1.25,2.5,14.75,15]}}})
 model('element_turn',{'from':[2,0,2],'to':[14,12,14],'faces':{'north':{'texture':'demo:block/green','uv':[0,0,16,16],'cullface':'north'},'up':{'texture':'demo:block/green'}}},{'origin':[8,6,8],'axis':'y','angle':22.5,'rescale':True})
 model('plane',{'from':[0,8,0],'to':[16,8,16],'shade':False,'faces':{'up':{'texture':'demo:block/green'},'down':{'texture':'demo:block/green'}}})
 model('overhang',{'from':[-1,0,0],'to':[17,16,16],'faces':{'north':{'texture':'demo:block/green','uv':[0,0,16,16]}}})
 model('unsupported_precision',{'from':[0.1,0,0],'to':[16,16,16],'faces':{'north':{'texture':'demo:block/green'}}})
 model('unsupported_angle',{'from':[0,0,0],'to':[16,16,16],'faces':{'north':{'texture':'demo:block/green'}}},{'origin':[8,8,8],'axis':'y','angle':30})
