#!/usr/bin/env python3
import importlib.util,pathlib,tempfile,zipfile,hashlib
path=pathlib.Path(__file__).resolve().parents[1]/'tools/prepare_local_pack_overlay.py'
spec=importlib.util.spec_from_file_location('overlay',path);m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
with tempfile.TemporaryDirectory() as d:
    p=pathlib.Path(d);base=p/'base.zip';pack=p/'pack.zip';out=p/'out.zip'
    name='assets/demo/models/test.json'
    with zipfile.ZipFile(base,'w') as z:
        z.writestr(name,'{"base":1}');z.writestr('assets/demo/models/keep.json','{}');z.writestr('assets/demo/sounds/skip.ogg','not an asset')
    with zipfile.ZipFile(pack,'w') as z:
        z.writestr('pack.mcmeta','{}');z.writestr(name,'{"replacement":1}');z.writestr('assets/demo/models/new.json','{}');z.writestr('assets/demo/shaders/held.txt','never')
    b=hashlib.sha256(base.read_bytes()).hexdigest();h=hashlib.sha1(pack.read_bytes()).hexdigest()
    a=m.overlay(base,pack,out,b,h,True);assert(a['replaced']==1 and a['held']==2 and not a['complete'])
    with zipfile.ZipFile(out) as z:
        assert set(z.namelist())=={name,'assets/demo/models/keep.json'} and z.read(name)==b'{"replacement":1}'
    assert hashlib.sha256(base.read_bytes()).hexdigest()==b
    try:m.overlay(base,pack,p/'no.zip',b,h,False)
    except ValueError:pass
    else:raise AssertionError
    with zipfile.ZipFile(p/'bad.zip','w') as z:z.writestr('pack.mcmeta','{}');z.writestr('../evil','{}')
    try:m.overlay(base,p/'bad.zip',p/'badout.zip',b,hashlib.sha1((p/'bad.zip').read_bytes()).hexdigest(),True)
    except ValueError:pass
    else:raise AssertionError
    assert not (p/'badout.zip').exists()
    print('Owner local inert overlay replacement, unsupported held, originals unchanged and traversal rejected PASS')
