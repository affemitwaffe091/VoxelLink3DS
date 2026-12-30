#!/usr/bin/env python3
"""Private local icon selection. No rendering of complex/tinted models guessed."""
import argparse,hashlib,json,pathlib,re,struct,zipfile
from generate_craft_rules import ident,bounded,zipread

def qualify(z,item):
    ns,name=ident(item)
    def read(path):
        return json.loads(zipread(z,path))
    def model_ref(ref,default):
        if not isinstance(ref,str):raise ValueError('model reference')
        return ident(ref if ':' in ref else default+':'+ref)
    try:
        root=read('assets/'+ns+'/items/'+name+'.json')
        if set(root)!={'model'}:return None
        m=root['model']
        if not isinstance(m,dict) or m.get('type')!='minecraft:model' or set(m)-{'type','model'}:return None
        model_ns,model_name=model_ref(m['model'],ns)
        seen=set();textures={};kind=0
        for _ in range(8):
            key=(model_ns,model_name)
            if key in seen:return None
            seen.add(key)
            if model_ns=='minecraft' and model_name in ('item/generated','item/handheld','item/handheld_rod'):
                if set(textures)-{'layer0','particle'} or 'layer0' not in textures:return None
                tex=textures['layer0'];kind=1;break
            if model_ns=='minecraft' and model_name=='block/cube_all':
                if set(textures)-{'all','particle'} or 'all' not in textures:return None
                tex=textures['all'];kind=2;break
            model=read('assets/'+model_ns+'/models/'+model_name+'.json')
            if not isinstance(model,dict) or set(model)-{'parent','textures','display','gui_light','ambientocclusion'}:return None
            for k,v in model.get('textures',{}).items():
                if not isinstance(v,str):return None
                if k not in textures:textures[k]=v if v.startswith('#') or ':' in v else model_ns+':'+v
            if 'parent' not in model:return None
            model_ns,model_name=model_ref(model['parent'],model_ns)
        if not kind:return None
        visited=set()
        while tex.startswith('#'):
            if tex in visited:return None
            visited.add(tex);tex=textures.get(tex[1:],'')
        tns,tname=model_ref(tex,model_ns)
        path='assets/'+tns+'/textures/'+tname+'.png'
        if path+'.mcmeta' in z.NameToInfo:return None
        info=z.getinfo(path)
        if not 33<=info.file_size<=64*1024:return None
        png=z.read(info)
        if png[:8]!=b'\x89PNG\r\n\x1a\n' or png[12:16]!=b'IHDR' or struct.unpack('>II',png[16:24])!=(16,16) or png[28]!=0:return None
        return path,png,kind
    except (KeyError,ValueError,TypeError,AttributeError):return None

def convert(archive,reports,proto,expected):
    with archive.open('rb') as f:actual=hashlib.file_digest(f,'sha256').hexdigest()
    if actual!=expected.lower():raise ValueError('archive digest mismatch')
    registry=bounded(reports/'registries.json',16*1024*1024)
    entries=json.loads(registry)['minecraft:item']['entries']
    if not 1<=len(entries)<=8192:raise ValueError('item registry count')
    source=hashlib.sha256(b'VII1\0'+bytes.fromhex(actual)+hashlib.sha256(registry).digest())
    rows=[];blobs={};payload=bytearray();ids=set();flat=swatch=unknown=0
    with zipfile.ZipFile(archive) as z:
        if len(z.namelist())!=len(set(z.namelist())):raise ValueError('duplicate archive path')
        for name,value in sorted(entries.items()):
            ident(name);i=value['protocol_id']
            if type(i)is not int or not 0<=i<=0x7fffffff or i in ids:raise ValueError('invalid item id')
            ids.add(i);result=qualify(z,name) if i else None
            if result is None:unknown+=1;continue
            path,png,kind=result;key=hashlib.sha256(png).digest()
            if key not in blobs:
                if len(payload)+len(png)>8*1024*1024:raise ValueError('payload budget')
                blobs[key]=(len(payload),len(png));payload.extend(png)
            offset,length=blobs[key]
            rows.append((i,offset,length,kind));source.update(name.encode()+b'\0'+path.encode()+b'\0'+key+bytes([kind]))
            if kind==1:flat+=1
            else:swatch+=1
    if not rows:raise ValueError('no supported icons')
    digest=source.digest()
    table=b'VII1'+struct.pack('>III',proto,len(rows),len(payload))+digest
    table+=b''.join(struct.pack('>IIIBBBB',i,o,n,k,0,0,0) for i,o,n,k in sorted(rows))+payload
    return table,{'protocol':proto,'items':len(rows),'flat':flat,'block_swatch':swatch,'unknown':unknown,'unique_png':len(blobs),
                  'archive_sha256':actual,'registry_sha256':hashlib.sha256(registry).hexdigest(),
                  'source_sha256':digest.hex(),'table_sha256':hashlib.sha256(table).hexdigest(),'bytes':len(table)}
def main():
    a=argparse.ArgumentParser()
    a.add_argument('--archive',type=pathlib.Path,required=True);a.add_argument('--reports',type=pathlib.Path,required=True)
    a.add_argument('--protocol',type=int,required=True);a.add_argument('--expected-archive-sha',required=True)
    a.add_argument('--output',type=pathlib.Path,required=True);p=a.parse_args()
    if not 1<=p.protocol<=0x7fffffff:a.error('invalid protocol')
    table,receipt=convert(p.archive,p.reports,p.protocol,p.expected_archive_sha)
    p.output.write_bytes(table);print(json.dumps(receipt,sort_keys=True))
if __name__=='__main__':main()
