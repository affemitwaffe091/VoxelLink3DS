#!/usr/bin/env python3
import hashlib,json,pathlib,struct,sys,tempfile,zipfile,zlib
sys.dont_write_bytecode=True
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]/'tools'))
from generate_item_icons import convert
def chunk(tag,data):
    return struct.pack('>I',len(data))+tag+data+struct.pack('>I',zlib.crc32(tag+data))
png=b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',16,16,8,6,0,0,0))+chunk(b'IDAT',zlib.compress((b'\0'+bytes([0,255,0,255])*16)*16))+chunk(b'IEND',b'')
with tempfile.TemporaryDirectory() as tmp:
    root=pathlib.Path(tmp);zip_path=root/'assets.zip';reports=root/'reports';reports.mkdir()
    entries={f'minecraft:{name}':{'protocol_id':i} for i,name in enumerate(['air','simple','block','complex','animated'])}
    (reports/'registries.json').write_text(json.dumps({'minecraft:item':{'entries':entries}}))
    with zipfile.ZipFile(zip_path,'w') as z:
        def data(path,obj):z.writestr('assets/minecraft/'+path,json.dumps(obj))
        for name in ['simple','block','animated']:
            data('items/'+name+'.json',{'model':{'type':'minecraft:model','model':'minecraft:item/'+name}})
        data('items/complex.json',{'model':{'type':'minecraft:composite','models':[]}})
        data('models/item/simple.json',{'parent':'minecraft:item/generated','textures':{'layer0':'minecraft:item/simple'}})
        data('models/item/block.json',{'parent':'minecraft:block/cube_all','textures':{'all':'minecraft:item/simple'}})
        data('models/item/animated.json',{'parent':'minecraft:item/generated','textures':{'layer0':'minecraft:item/animated'}})
        z.writestr('assets/minecraft/textures/item/simple.png',png);z.writestr('assets/minecraft/textures/item/animated.png',png)
        z.writestr('assets/minecraft/textures/item/animated.png.mcmeta','{}')
    digest=hashlib.sha256(zip_path.read_bytes()).hexdigest()
    table,receipt=convert(zip_path,reports,779,digest)
    assert receipt['items']==2 and receipt['flat']==1 and receipt['block_swatch']==1 and receipt['unknown']==3 and receipt['unique_png']==1
    assert len(table)==48+2*16+len(png)
    try:convert(zip_path,reports,779,'00'*32)
    except ValueError:pass
    else:raise AssertionError('digest gate missing')
print('PASS local icon generator model guards, animation/complex fallback, dedup and digest')
