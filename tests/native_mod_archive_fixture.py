#!/usr/bin/env python3
# Original neutral fixture: stored padding represents ignored binary data, never executed.
import hashlib,json,pathlib,sys,zipfile
out=pathlib.Path(sys.argv[1]);out.mkdir(parents=True,exist_ok=True)
metadata={'schemaVersion':1,'id':'native_fixture','version':'1.0.0','environment':'*','depends':{'fabricloader':'>=0.16','minecraft':['1.21.1','1.21.2']},'breaks':{'bad_fixture':'*'},'recommends':{'extra_fixture':'*'},'suggests':{'optional_fixture':'*'},'conflicts':{'advisory_fixture':'>=1'},'provides':['virtual_fixture'],'license':['MIT'],'jars':[{'file':'META-INF/jars/child.jar'}],'entrypoints':{'main':['neutral.Entry']}}
def make(name,extra,child=True):
 p=out/name
 with zipfile.ZipFile(p,'w') as z:
  z.writestr('fabric.mod.json',json.dumps(metadata))
  if child:z.writestr('META-INF/jars/child.jar',b'neutral nested declaration, never read')
  z.writestr('assets/native_fixture/bedrock/entity/models/example.geo.json','{"neutral":true}')
  z.writestr('assets/native_fixture/animations/example.animation.json','{}')
  z.writestr('assets/native_fixture/bedrock/entity/posers/example.json','{}')
  z.writestr('assets/native_fixture/bedrock/entity/resolvers/example.json','{}')
  z.writestr('assets/native_fixture/textures/item/example.png',b'neutral')
  z.writestr('data/native_fixture/recipe/example.json','{}')
  extra(z)
 h1=hashlib.sha1();h512=hashlib.sha512()
 with p.open('rb') as f:
  while b:=f.read(1024*1024):h1.update(b);h512.update(b)
 (out/(name+'.id')).write_text(f'{p.stat().st_size} {h1.hexdigest()} {h512.hexdigest()}\n')
def big(z):
 with z.open('ignored/neutral-padding.bin','w') as f:
  chunk=bytes(1024*1024)
  for _ in range(136): f.write(chunk)
make('large.jar',big)
make('traversal.jar',lambda z:z.writestr('../outside','bad'))
make('collision.jar',lambda z:(z.writestr('Ignore/Foo','x'),z.writestr('ignore/foo','y')))
make('prefix.jar',lambda z:(z.writestr('ordinary','x'),z.writestr('ordinary/child','y')))

make('missing-nested.jar',lambda z:None,child=False)
