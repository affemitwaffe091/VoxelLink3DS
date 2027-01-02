#!/usr/bin/env python3
"""Independent generated neutral texture replacement through real VFT4 projector."""
import hashlib,json,pathlib,subprocess,sys,tempfile,zipfile,struct,zlib,importlib.util
root=pathlib.Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('overlay',root/'tools/prepare_local_pack_overlay.py');m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
def png(rgba):
    def chunk(tag,data):return struct.pack('>I',len(data))+tag+data+struct.pack('>I',zlib.crc32(tag+data))
    return b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>2I5B',16,16,8,6,0,0,0))+chunk(b'IDAT',zlib.compress((b'\0'+bytes(rgba)*16)*16))+chunk(b'IEND',b'')
with tempfile.TemporaryDirectory() as d:
    p=pathlib.Path(d);base=p/'base.zip';pack=p/'pack.zip';out=p/'private.zip';states=p/'states.json'
    names=('neutral_override','neutral_untouched')
    with zipfile.ZipFile(base,'w') as z:
        for i,name in enumerate(names):
            z.writestr('assets/minecraft/blockstates/'+name+'.json',json.dumps({'variants':{'':{'model':'minecraft:block/'+name}}}))
            z.writestr('assets/minecraft/models/block/'+name+'.json',json.dumps({'textures':{'all':'minecraft:block/'+name},'elements':[{'from':[0,0,0],'to':[16,16,16],'faces':{f:{'texture':'#all','cullface':f} for f in ('west','east','down','up','north','south')}}]}))
            z.writestr('assets/minecraft/textures/block/'+name+'.png',png((11,22,33,255) if i==0 else (80,100,120,255)))
    with zipfile.ZipFile(pack,'w') as z:z.writestr('pack.mcmeta','{}');z.writestr('assets/minecraft/textures/block/'+names[0]+'.png',png((200,25,90,255)))
    report={'minecraft:air':{'states':[{'id':0}]}}
    for i,name in enumerate(names):report['minecraft:'+name]={'states':[{'id':i+1}]}
    states.write_text(json.dumps(report))
    a=m.overlay(base,pack,out,hashlib.sha256(base.read_bytes()).hexdigest(),hashlib.sha1(pack.read_bytes()).hexdigest(),True);assert(a['replaced']==1 and a['held']==0)
    for src,dst in ((base,p/'base.vft'),(out,p/'candidate.vft')):
        subprocess.run([sys.executable,str(root/'tools/project_full_vanilla.py'),str(src),str(states),str(dst),'--protocol','779','--authorized'],check=True)
    manifest=p/'receipt.vlo'
    subprocess.run([sys.executable,str(root/'tools/prepare_texture_override_manifest.py'),'--base',str(p/'base.vft'),'--candidate',str(p/'candidate.vft'),'--pack',str(pack),'--output',str(manifest),'--authorized'],check=True)
    subprocess.run([sys.argv[1],str(p/'base.vft'),str(p/'candidate.vft'),str(manifest)],check=True)
