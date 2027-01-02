#!/usr/bin/env python3
"""Convert *observed* matching Fabric runtime facts into NFG1. No visual-JSON inference.
Independent manifest pins exact artifacts; baseline 767 reports/map preserve existing native IDs.
Runtime observation IDs are never used as server-specific numeric remapping.
"""
import argparse,hashlib,json,math,pathlib,re,struct
p=argparse.ArgumentParser();p.add_argument('report',type=pathlib.Path);p.add_argument('identity',type=pathlib.Path);p.add_argument('baseline',type=pathlib.Path);p.add_argument('mapping',type=pathlib.Path);p.add_argument('output',type=pathlib.Path);p.add_argument('--format',type=int,choices=(1,3,4),default=4);a=p.parse_args()
raw=a.report.read_bytes();assert 0<len(raw)<=48*1024*1024
r=json.loads(raw);identity=json.loads(a.identity.read_text());assert r['game']==identity['game_version']=='1.21.1' and r['loader']==identity['fabric_loader'] and r['api']==identity['fabric_api'] and identity['protocol']==767
baseline=json.loads((a.baseline/'registries.json').read_text());baseline_blocks=json.loads((a.baseline/'blocks.json').read_text())
text=a.mapping.read_text();maps={}
for name,body in re.findall(r'MappingRun\s+(\w+)\[\]\s*=\s*\{(.*?)\};',text,re.S):
 m={}
 for x,y,n in re.findall(r'\{(\d+),(\d+),(\d+)\}',body):
  x,y,n=map(int,(x,y,n));assert n>0 and n<=65536
  for i in range(n):assert x+i not in m;m[x+i]=y+i
 maps[name]=m
assert len(maps['block_state'])==26684 and len(maps['block'])==1060 and len(maps['item'])==1333
B=bytearray(b'NFG1');u8=lambda x:B.extend(struct.pack('>B',x));u16=lambda x:B.extend(struct.pack('>H',x));u32=lambda x:B.extend(struct.pack('>I',x));f32=lambda x:B.extend(struct.pack('>f',x));f64=lambda x:B.extend(struct.pack('>d',x))
def string(x):
 x=x.encode('ascii');assert len(x)<=65535 and all(33<=c<=126 for c in x);u16(len(x));B.extend(x)
def ident(x):assert re.fullmatch('[a-z0-9_.-]+:[a-z0-9_./-]+',x) and len(x)<=192;return x
def stable(reg, rows):
 base=baseline.get(reg,{}).get('entries',{});mapname=reg.removeprefix('minecraft:');mapping=maps.get(mapname,{})
 out={};reserved={True:0x20000000,False:0x10000000};seen=set();used_ids=set()
 for row in sorted(rows,key=lambda x:x['name']):
  name=ident(row['name']);assert name not in out and row['raw'] not in seen;seen.add(row['raw']);old=base.get(name);canonical=mapping.get(old['protocol_id']) if old else None
  if canonical is None: known=old is not None;canonical=reserved[known];reserved[known]+=1
  assert canonical not in used_ids;used_ids.add(canonical);out[name]=canonical
 return out
regids={name:stable(name,rows) for name,rows in r['registries'].items()};registry_rows={name:{row['name']:row['raw'] for row in rows} for name,rows in r['registries'].items()}
assert 0<len(regids)<=256 and sum(len(x) for x in regids.values())<=65536
u16(a.format);u32(767);string(identity['game_version']);string(identity['fabric_loader']);string(identity['fabric_api']);source=hashlib.sha256(raw).hexdigest();string(source)
artifacts=sorted(identity['artifacts'],key=lambda x:x['mod_id']);assert all(r['loaded_mods'].get(x['mod_id'])==x['version'] for x in artifacts);assert 0<len(artifacts)<=64 and len({x['mod_id'] for x in artifacts})==len(artifacts) and sum(x['size'] for x in artifacts)<=512*1024*1024;u16(len(artifacts))
for artifact in artifacts:
 assert re.fullmatch('[a-z][a-z0-9_-]{1,63}',artifact['mod_id']) and 0<artifact['size']<=192*1024*1024 and re.fullmatch('[0-9a-f]{40}',artifact['sha1']) and re.fullmatch('[0-9a-f]{128}',artifact['sha512']);string(artifact['mod_id']);string(artifact['version']);u32(artifact['size']);string(artifact['sha1']);string(artifact['sha512'])
u16(len(regids))
for name,ids in sorted(regids.items()):string(ident(name));u32(len(ids));[(u32(i),string(n)) for n,i in sorted(ids.items())]
# Shape observations may be absent or explicitly context-dependent. Do not invent a cube.
shapes=[];shapeids={}
def shape(value):
 if value is None:return 65535
 boxes=tuple(sorted(tuple(x) for x in value));assert len(boxes)<=16
 for q in boxes:
  assert len(q)==6 and all(math.isfinite(x) for x in q) and -.25<=q[0]<q[3]<=1.25 and -.25<=q[1]<q[4]<=2 and -.25<=q[2]<q[5]<=1.25 and sum(a<0 or b>1 for a,b in zip(q[:3],q[3:]))<=1
 if boxes not in shapeids:assert len(shapes)<4096;shapeids[boxes]=len(shapes);shapes.append(boxes)
 return shapeids[boxes]
# All matching registry entries are mapped from independent baseline name+tuple, never raw current ID.
blockrows=[];states_by_raw={};reserved={True:0x20000000,False:0x10000000};used=set()
for block in sorted(r['blocks'],key=lambda x:x['name']):
 name=block['name'];bid=regids['minecraft:block'][name];props=block['properties'];assert len(props)<=16 and len({x['name'] for x in props})==len(props);old=baseline_blocks.get(name);oldstates={tuple(sorted(s.get('properties',{}).items())):s['id'] for s in old['states']} if old else {};rows=[];tuple_seen=set();bytuple={}
 for state in block['states']:
  values=tuple(state['values']);assert len(values)==len(props) and all(v in p['values'] for v,p in zip(values,props));key=tuple(sorted((p['name'],v) for p,v in zip(props,values)));assert key not in tuple_seen;tuple_seen.add(key);bytuple[key]=state
 # Stable high-range state IDs generated in property tuple order; serialized state array remains actual StateManager iteration order.
 local={}
 for key,state in sorted(bytuple.items()):
  oldid=oldstates.get(key);sid=maps['block_state'].get(oldid)
  if sid is None:known=old is not None;sid=reserved[known];reserved[known]+=1
  assert sid not in used and state['raw'] not in states_by_raw;used.add(sid);states_by_raw[state['raw']]=sid;local[key]=sid
 for state in block['states']:
  key=tuple(sorted((p['name'],v) for p,v in zip(props,state['values'])));rows.append((local[key],state,shape(state.get('collision')),shape(state.get('selection'))))
 assert len(rows)==math.prod(len(x['values']) for x in props) and block['default_raw'] in {s['raw'] for _,s,_,_ in rows}
 blockrows.append((bid,props,rows,states_by_raw[block['default_raw']]))
assert len(states_by_raw)<=65536 and len(blockrows)<=16384
u16(len(shapes));assert sum(len(x) for x in shapes)<=32768
for boxes in shapes:
 u8(len(boxes));[f64(v) for q in boxes for v in q]
u32(len(blockrows))
for bid,props,rows,default in sorted(blockrows,key=lambda x:x[0]):
 u32(bid);u8(len(props))
 for prop in props:
  string(prop['name']);vs=prop['values'];assert 0<len(vs)<=256 and len(vs)==len(set(vs));u16(len(vs));[string(v) for v in vs]
 u32(default);u32(len(rows))
 for sid,s,c,sel in rows:
  u32(sid);[u8(p['values'].index(v)) for p,v in zip(props,s['values'])];u16(c);u16(sel);f32(s.get('hardness',-2));u8(s.get('flags',4));f32(s.get('friction',-1));f32(s.get('speed',-1));f32(s.get('jump',-1))
items=sorted((regids['minecraft:item'][v['name']],v) for v in r['items']);u32(len(items))
for i,v in items:u32(i);u16(v.get('stack',0));u32(v.get('damage',0xffffffff));u8(bool(v.get('custom',True)))
entities=sorted((regids['minecraft:entity_type'][v['name']],v) for v in r['entities']);assert len(entities)<=65535;u16(len(entities))
for i,v in entities:u32(i);f32(v.get('width',-1));f32(v.get('height',-1));f32(v.get('eye',-1));u8(bool(v.get('dynamic',True)))
mining=sorted((states_by_raw[v['state_raw']],0 if v.get('item') is None else regids['minecraft:item'][v['item']],v['speed'],v['correct']) for v in r.get('mining',[]));u32(len(mining))
for s,i,v,c in mining:u32(s);u32(i);f32(v);u8(bool(c))
if a.format==1:u32(0)
else:
 recipes=sorted(r.get('recipes',[]),key=lambda x:x['id']);assert len(recipes)<=4096 and len({x['id'] for x in recipes})==len(recipes);u32(len(recipes));alternative_total=0
 for recipe in recipes:
  kind=recipe['kind'];ingredients=recipe['ingredients'];output=regids['minecraft:item'].get(recipe.get('output'),0);count=recipe['count'] if output else 0
  if kind<2 and (not output or sum(len(x['alternatives']) for x in ingredients)>32768-alternative_total):kind=2;ingredients=[]
  string(ident(recipe['id']));string(ident(recipe['serializer']));u8(recipe['category'] if kind<2 else 255);u8(kind);u8(recipe['width'] if kind==0 else 0);u8(recipe['height'] if kind==0 else 0);u32(output);u16(count);u8(len(ingredients))
  for ingredient in ingredients:
   ids=sorted({regids['minecraft:item'][v] for v in ingredient['alternatives']});assert len(ids)<=512 and all(ids);alternative_total+=len(ids);u16(len(ids));[u32(v) for v in ids];rem=ingredient['remainder'];u32(0 if rem=='none' else 0xffffffff if rem=='unknown' else regids['minecraft:item'][rem])
 # Opaque codec-serialized existing components, never treated as custom behavior.
 components=[];component_bytes=0
 for i,v in items:
  values=[]
  for key,encoded in sorted(v.get('components',{}).items()):
   data=encoded.encode('utf-8');assert 0<len(data)<=32768 and component_bytes+len(data)<=2*1024*1024;component_bytes+=len(data);values.append((key,data))
  if values:components.append((i,values))
 u32(len(components))
 for i,values in components:
  u32(i);u16(len(values))
  for key,data in values:string(ident(key));u32(len(data));B.extend(data)
 environment=sorted((states_by_raw[s['raw']],s['environment']) for b in r['blocks'] for s in b['states'] if 'environment' in s);u32(len(environment))
 for i,v in environment:
  u32(i);f32(v['water']);f32(v['lava']);u8(v['flags']);f32(v.get('stuck_xz',-1));f32(v.get('stuck_y',-1));u8(v.get('bubble',0)&255);u8(v.get('interaction',-1)&255)
 interactions=[(i,v['interaction']) for i,v in items if 'interaction' in v];u32(len(interactions))
 for i,v in interactions:u32(i);u8(v&255)
if a.format>=4:
 tags=r['tags'];assert 0<len(tags)<=8 and sum(len(v) for v in tags.values())<=8192;u16(len(tags));members=0
 for reg,rows in sorted(tags.items()):
  string(ident(reg));u32(len(rows));assert reg in regids
  for tag,names in sorted(rows.items()):
   string(ident(tag));ids=sorted(regids[reg][name] for name in names);assert len(ids)==len(set(ids)) and len(ids)<=65536 and members+len(ids)<=262144;members+=len(ids);u32(len(ids));[u32(i) for i in ids]
assert len(B)<=12*1024*1024 and not a.output.exists();a.output.write_bytes(B);print('NFG format',a.format,'source',source,'bytes',len(B),'sha256',hashlib.sha256(B).hexdigest(),'registries',len(regids),'blocks',len(blockrows),'states',len(states_by_raw),'shapes',len(shapes),'items',len(items),'entities',len(entities),'mining',len(mining))

receipt={'format':a.format,'identity':identity,'source_sha256':source,'size':len(B),'sha1':hashlib.sha1(B).hexdigest(),'sha512':hashlib.sha512(B).hexdigest(),'sha256':hashlib.sha256(B).hexdigest()}
receipt_path=a.output.with_suffix(a.output.suffix+'.receipt.json');assert not receipt_path.exists();receipt_path.write_text(json.dumps(receipt,indent=2)+'\n')

vnf=a.output.with_suffix(a.output.suffix+'.vnf');assert not vnf.exists();lines=[f"VNF1 {a.format} {len(B)} {source} {receipt['sha1']} {receipt['sha512']}",f"{identity['game_version']} 767 {identity['fabric_loader']} {identity['fabric_api']} {len(artifacts)}"]
lines.extend(f"{v['mod_id']} {v['version']} {v['size']} {v['sha1']} {v['sha512']}" for v in artifacts);vnf.write_text('\n'.join(lines+['END','']))
