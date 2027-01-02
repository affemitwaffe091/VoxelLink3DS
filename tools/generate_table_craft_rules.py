#!/usr/bin/env python3
"""Local exact 3x3 recipe pattern metadata. Explicit no-remainder candidates only."""
import argparse,hashlib,itertools,json,pathlib,struct,zipfile
from generate_craft_rules import ident,bounded,zipread

def convert(jar,reports,protocol,expected_jar,pairs,with_remainders=False):
    if not 1<=len(pairs)<=512:raise ValueError('allowlist count')
    with jar.open('rb') as f:actual_jar=hashlib.file_digest(f,'sha256').hexdigest()
    if actual_jar!=expected_jar.lower():raise ValueError('jar digest mismatch')
    registry=bounded(reports/'registries.json',16*1024*1024)
    entries=json.loads(registry)['minecraft:item']['entries']
    format_id=b'VCT2' if with_remainders else b'VCT1'
    source=hashlib.sha256(format_id+b'\0'+bytes.fromhex(actual_jar)+hashlib.sha256(registry).digest())
    rows={};remainders={}
    with zipfile.ZipFile(jar) as z:
        def read_resource(kind,name):
            ns,path=ident(name);path='data/'+ns+'/'+kind+'/'+path+'.json'
            data=zipread(z,path);source.update(path.encode()+b'\0'+hashlib.sha256(data).digest());return json.loads(data)
        def components(name):
            ns,path=ident(name);p=reports/ns/'components'/'item'/(path+'.json')
            if not p.resolve().is_relative_to(reports.resolve()):raise ValueError('report outside root')
            data=bounded(p,1024*1024);source.update(name.encode()+b'\0'+hashlib.sha256(data).digest());return json.loads(data)['components']
        def item_id(name):
            n=entries[name]['protocol_id']
            if type(n) is not int or not 1<=n<=0x7fffffff:raise ValueError('invalid item id')
            return n
        def tag_values(tag,seen=()):
            if tag in seen or len(seen)>=8:raise ValueError('tag recursion')
            values=read_resource('tags/item',tag).get('values',[])
            if not isinstance(values,list) or len(values)>512:raise ValueError('tag bound')
            result=set()
            for v in values:
                if not isinstance(v,str):raise ValueError('unsupported tag entry')
                if v.startswith('#'):result.update(tag_values(v[1:],seen+(tag,)))
                else:ident(v);result.add(v)
                if len(result)>512:raise ValueError('tag closure bound')
            return result
        def accepts(ingredient,name):
            ident(name)
            if not isinstance(ingredient,str):return False
            if ingredient.startswith('#'):
                return name in tag_values(ingredient[1:])
            return ingredient==name
        for pair in sorted(pairs):
            recipe,args=pair.split('=',1);inputs=args.split(',')
            if not 1<=len(inputs)<=9:raise ValueError('input count')
            q=read_resource('recipe',recipe);kind=q.get('type')
            result=q.get('result',{})
            if not isinstance(result,dict) or not {'id'}<=set(result)<={'id','count'}:raise ValueError('unsupported result')
            output=result['id'];ident(output);amount=result.get('count',1)
            limit=components(output).get('minecraft:max_stack_size')
            if type(amount) is not int or type(limit) is not int or not 1<=amount<=min(limit,65535):raise ValueError('result count')
            for name in inputs:
                c=components(name);keys=[k for k in c if 'remainder' in k];remaining=0
                if keys:
                    if not with_remainders or keys!=['minecraft:use_remainder']:raise ValueError('remainder component')
                    value=c[keys[0]]
                    if not isinstance(value,dict) or set(value)!={'id'}:raise ValueError('unsupported remainder')
                    output_remainder=value['id'];rc=components(output_remainder)
                    if any('remainder' in k for k in rc) or type(rc.get('minecraft:max_stack_size')) is not int or rc['minecraft:max_stack_size']<1:raise ValueError('unsupported remainder output')
                    remaining=item_id(output_remainder)
                id=item_id(name)
                if id in remainders and remainders[id]!=remaining:raise ValueError('ambiguous remainder')
                remainders[id]=remaining
            ids=[item_id(name) for name in inputs]
            if kind=='minecraft:crafting_shapeless':
                ingredients=q.get('ingredients')
                if not isinstance(ingredients,list) or len(ingredients)!=len(inputs) or not all(accepts(a,b) for a,b in zip(ingredients,inputs)):raise ValueError('ingredient mismatch')
                patterns=[(1,tuple(sorted(ids+[0]*(9-len(ids)))))]
            elif kind=='minecraft:crafting_shaped':
                pat=q.get('pattern');key=q.get('key')
                if not isinstance(pat,list) or not 1<=len(pat)<=3 or not all(isinstance(s,str) and 1<=len(s)<=3 and len(s)==len(pat[0]) for s in pat) or not isinstance(key,dict):raise ValueError('unsupported shape')
                height,width=len(pat),len(pat[0])
                symbols=[c for row in pat for c in row if c!=' ']
                if len(symbols)!=len(inputs) or any(c not in key for c in symbols) or not all(accepts(key[c],name) for c,name in zip(symbols,inputs)):raise ValueError('ingredient mismatch')
                iterator=iter(ids);grid=[[next(iterator) if c!=' ' else 0 for c in row] for row in pat]
                if not any(grid[0]) or not any(grid[-1]) or not any(row[0] for row in grid) or not any(row[-1] for row in grid):raise ValueError('untrimmed shape')
                patterns=[]
                for mirror in (False,True):
                    for dy in range(4-height):
                        for dx in range(4-width):
                            g=[0]*9
                            for y in range(height):
                                for x in range(width):g[(dy+y)*3+dx+x]=grid[y][width-1-x if mirror else x]
                            patterns.append((0,tuple(g)))
            else:raise ValueError('unsupported recipe type')
            for pattern in patterns:
                value=(item_id(output),amount)
                if pattern in rows and rows[pattern]!=value:raise ValueError('ambiguous recipe')
                rows[pattern]=value
    if not 1<=len(rows)<=4096:raise ValueError('row count')
    digest=source.digest()
    table=format_id+struct.pack('>II',protocol,len(rows))+digest
    for (mode,pattern),(out,amount) in sorted(rows.items()):
        table+=struct.pack('>BBH10I',mode,0,amount,*pattern,out)
        if with_remainders:table+=struct.pack('>9I',*(remainders.get(id,0) for id in pattern))
    return table,{'protocol':protocol,'patterns':len(rows),'jar_sha256':actual_jar,'registry_sha256':hashlib.sha256(registry).hexdigest(),
                  'source_sha256':digest.hex(),'table_sha256':hashlib.sha256(table).hexdigest()}
def expand_reviewed(jar,reports,expected_jar,recipes,with_remainders=False):
    """Expand explicitly reviewed names using exact direct local metadata.

    Repeated identical ingredients share one selected variant. Mixed variants
    remain explicit --allow entries. Bounded direct tag closure; no unreviewed recipe
    types, no component-changing or remainder-producing ingredients.
    """
    if not 1<=len(recipes)<=128 or len(set(recipes))!=len(recipes):raise ValueError('review recipe count')
    with jar.open('rb') as f:actual=hashlib.file_digest(f,'sha256').hexdigest()
    if actual!=expected_jar.lower():raise ValueError('jar digest mismatch')
    entries=json.loads(bounded(reports/'registries.json',16*1024*1024))['minecraft:item']['entries']
    pairs=[]
    with zipfile.ZipFile(jar) as z:
        def resource(kind,name):
            ns,path=ident(name);return json.loads(zipread(z,'data/'+ns+'/'+kind+'/'+path+'.json'))
        def tag_values(tag,seen=()):
            if tag in seen or len(seen)>=8:raise ValueError('tag recursion')
            values=resource('tags/item',tag).get('values',[])
            if not isinstance(values,list) or len(values)>512:raise ValueError('tag bound')
            result=set()
            for v in values:
                if not isinstance(v,str):raise ValueError('unsupported tag entry')
                if v.startswith('#'):result.update(tag_values(v[1:],seen+(tag,)))
                else:ident(v);result.add(v)
                if len(result)>512:raise ValueError('tag closure bound')
            return sorted(result)
        def supported(name):
            if not isinstance(name,str) or name.startswith('#'):return False
            ns,path=ident(name)
            if name not in entries:return False
            p=reports/ns/'components'/'item'/(path+'.json')
            if not p.resolve().is_relative_to(reports.resolve()):raise ValueError('report outside root')
            c=json.loads(bounded(p,1024*1024))['components']
            return with_remainders or not any('remainder' in k for k in c)
        for name in sorted(recipes):
            q=resource('recipe',name);kind=q.get('type')
            if kind=='minecraft:crafting_shapeless':ingredients=q.get('ingredients')
            elif kind=='minecraft:crafting_shaped':
                rows=q.get('pattern');key=q.get('key')
                if not isinstance(rows,list) or not 1<=len(rows)<=3 or not all(isinstance(row,str) and 1<=len(row)<=3 and len(row)==len(rows[0]) for row in rows) or not isinstance(key,dict):raise ValueError('unsupported shape')
                ingredients=[key[c] for row in rows for c in row if c!=' ']
            else:raise ValueError('unsupported recipe type')
            if not isinstance(ingredients,list) or not 1<=len(ingredients)<=9 or not all(isinstance(x,str) for x in ingredients):raise ValueError('unsupported ingredients')
            distinct=sorted(set(ingredients));choices=[];count=1
            for ingredient in distinct:
                options=tag_values(ingredient[1:]) if ingredient.startswith('#') else [ingredient]
                if not isinstance(options,list) or len(options)>512:raise ValueError('tag variants')
                options=sorted({x for x in options if supported(x)})
                if not options:raise ValueError('no supported direct ingredient')
                count*=len(options)
                if count>512 or len(pairs)+count>512:raise ValueError('reviewed candidate bound')
                choices.append(options)
            for choice in itertools.product(*choices):
                values=dict(zip(distinct,choice));pairs.append(name+'='+','.join(values[x] for x in ingredients))
    return pairs
def main():
    a=argparse.ArgumentParser()
    a.add_argument('--jar',type=pathlib.Path,required=True);a.add_argument('--reports',type=pathlib.Path,required=True)
    a.add_argument('--protocol',type=int,required=True);a.add_argument('--expected-jar-sha',required=True)
    a.add_argument('--allow',action='append',default=[],help='verified recipe=row-major input1,input2,... (no remainder)')
    a.add_argument('--reviewed-recipe',action='append',default=[],help='expand homogeneous direct ingredient choices for a reviewed exact recipe')
    a.add_argument('--with-remainders',action='store_true',help='allow reviewed exact one-item default remainder in same vacated slot');a.add_argument('--output',type=pathlib.Path,required=True);p=a.parse_args()
    if not 1<=p.protocol<=0x7fffffff:a.error('invalid protocol')
    pairs=p.allow+ (expand_reviewed(p.jar,p.reports,p.expected_jar_sha,p.reviewed_recipe,p.with_remainders) if p.reviewed_recipe else [])
    table,receipt=convert(p.jar,p.reports,p.protocol,p.expected_jar_sha,sorted(set(pairs)),p.with_remainders)
    receipt['candidate_variants']=len(set(pairs))
    p.output.write_bytes(table);print(json.dumps(receipt,sort_keys=True))
if __name__=='__main__':main()
