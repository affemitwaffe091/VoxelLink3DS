#!/usr/bin/env python3
"""Local factual recipe rules from explicit authorized, no-remainder candidates.
No raw game files or proprietary assets are exported. Caller verifies exact
recipe behavior (including no remainder) separately and supplies allowed pairs.
"""
import argparse,hashlib,json,pathlib,re,struct,zipfile

def ident(s):
    if not isinstance(s,str) or not re.fullmatch(r'[a-z0-9_]+:[a-z0-9_./-]+',s) or '..' in s or '//' in s:raise ValueError('invalid identifier')
    ns,name=s.split(':',1)
    if name.startswith('/') or name.endswith('/'):raise ValueError('invalid path')
    return ns,name
def bounded(path,maximum):
    if path.stat().st_size>maximum:raise ValueError('oversized report')
    raw=path.read_bytes()
    if len(raw)>maximum:raise ValueError('oversized report')
    return raw
def zipread(z,path):
    info=z.getinfo(path)
    if info.file_size>1024*1024:raise ValueError('oversized recipe/tag')
    raw=z.read(info)
    if len(raw)>1024*1024:raise ValueError('oversized recipe/tag')
    return raw
def convert(jar,reports,protocol,expected_jar,pairs):
    if not 1<=len(pairs)<=4096:raise ValueError('allowlist count')
    with jar.open('rb') as f:actual_jar=hashlib.file_digest(f,'sha256').hexdigest()
    if actual_jar!=expected_jar.lower():raise ValueError('jar digest mismatch')
    registry=bounded(reports/'registries.json',16*1024*1024)
    entries=json.loads(registry)['minecraft:item']['entries']
    source=hashlib.sha256(b'VCR1\0'+bytes.fromhex(actual_jar)+hashlib.sha256(registry).digest())
    rows=[];seen=set()
    with zipfile.ZipFile(jar) as z:
        def read_resource(kind,name):
            ns,path=ident(name);path='data/'+ns+'/'+kind+'/'+path+'.json'
            data=zipread(z,path);source.update(path.encode()+b'\0'+hashlib.sha256(data).digest());return json.loads(data)
        def components(name):
            ns,path=ident(name);p=reports/ns/'components'/'item'/(path+'.json')
            if not p.resolve().is_relative_to(reports.resolve()):raise ValueError('report outside root')
            data=bounded(p,1024*1024);source.update(name.encode()+b'\0'+hashlib.sha256(data).digest())
            return json.loads(data)['components']
        for pair in sorted(pairs):
            recipe,input_name=pair.split('=',1);ident(recipe);ident(input_name)
            q=read_resource('recipe',recipe)
            if q.get('type')!='minecraft:crafting_shapeless' or not isinstance(q.get('ingredients'),list) or len(q['ingredients'])!=1:raise ValueError('not single shapeless ingredient')
            ingredient=q['ingredients'][0]
            if not isinstance(ingredient,str):raise ValueError('unsupported ingredient form')
            if ingredient.startswith('#'):
                tag=read_resource('tags/item',ingredient[1:])
                # Only direct exact membership; recursive tags and replacements not guessed.
                if input_name not in tag.get('values',[]):raise ValueError('input not direct member of tag')
            elif ingredient!=input_name:raise ValueError('incorrect ingredient')
            result=q.get('result',{})
            if not isinstance(result,dict) or set(result)!={'id','count'}:raise ValueError('unsupported result fields/components')
            output=result['id'];ident(output);amount=result['count']
            input_components=components(input_name);output_components=components(output)
            if any('remainder' in key for key in input_components):raise ValueError('remainder component')
            limit=output_components.get('minecraft:max_stack_size')
            if type(amount) is not int or type(limit) is not int or not 1<=amount<=min(limit,65535):raise ValueError('invalid result count')
            i=entries[input_name]['protocol_id'];o=entries[output]['protocol_id']
            if type(i) is not int or type(o) is not int or not 1<=i<=0x7fffffff or not 1<=o<=0x7fffffff or i in seen:raise ValueError('invalid/ambiguous item ID')
            seen.add(i);rows.append((i,o,amount))
    digest=source.digest()
    table=b'VCR1'+struct.pack('>II',protocol,len(rows))+digest+b''.join(struct.pack('>IIH',*r) for r in sorted(rows))
    return table,{'protocol':protocol,'rules':len(rows),'jar_sha256':actual_jar,'registry_sha256':hashlib.sha256(registry).hexdigest(),
                  'source_sha256':digest.hex(),'table_sha256':hashlib.sha256(table).hexdigest()}
def main():
    a=argparse.ArgumentParser()
    a.add_argument('--jar',type=pathlib.Path,required=True);a.add_argument('--reports',type=pathlib.Path,required=True)
    a.add_argument('--protocol',type=int,required=True);a.add_argument('--expected-jar-sha',required=True)
    a.add_argument('--allow',action='append',required=True,help='verified recipe=input, one consumed item/no remainder')
    a.add_argument('--output',type=pathlib.Path,required=True);p=a.parse_args()
    if not 1<=p.protocol<=0x7fffffff:a.error('invalid protocol')
    table,receipt=convert(p.jar,p.reports,p.protocol,p.expected_jar_sha,p.allow)
    p.output.write_bytes(table);print(json.dumps(receipt,sort_keys=True))
if __name__=='__main__':main()
