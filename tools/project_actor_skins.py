#!/usr/bin/env python3
"""Independent bounded actor geometry with owner's local source UV regions.
Asset pixels remain private. Exact item IDs and default dimensions from
same-version local server reports, no network or user skin download.
"""
import argparse,json,os,struct,zipfile
from pathlib import Path
from owner_png_rgba import png
p=argparse.ArgumentParser()
p.add_argument('client',type=Path);p.add_argument('registries',type=Path);p.add_argument('dimensions',type=Path);p.add_argument('output',type=Path)
p.add_argument('--fauna',action='store_true',help='additional approximate adult survival species');p.add_argument('--appearances',action='store_true',help='additional exact named texture variants and metadata-driven overlays');p.add_argument('--gear2',action='store_true',help='layered dyeable armor and articulated elytra VAE2');p.add_argument('--families',action='store_true',help='broader independently authored mob and vehicle families');p.add_argument('--emit-native-recipe',type=Path,help='write metadata and source rectangles only, never pixels');p.add_argument('--variants',action='store_true',help='additional temperature variants, fleece and armor-stand frame');p.add_argument('--expanded',action='store_true',help='additional approximate adult vanilla models');p.add_argument('--protocol',type=int,required=True);p.add_argument('--authorized',action='store_true',required=True)
p.add_argument('--family-variants',action='store_true',help='additional actual entity texture variant silhouettes')
p.add_argument('--complete-entity-families',action='store_true',help='optional next resource generation ravager and animated fangs; does not alter prior generations')
a=p.parse_args()
if a.protocol!=779 or a.client.stat().st_size>64<<20:raise ValueError('input bound')
z=zipfile.ZipFile(a.client)
sheets={};tiles=[];dedup={};recipes=[]
def sheet(path):
 if path not in sheets:
  i=z.getinfo('assets/minecraft/textures/'+('' if path.startswith('block/') else 'entity/')+path+'.png')
  if i.file_size>1<<20:raise ValueError('texture bound')
  sheets[path]=png(z.read(i),True)
 return sheets[path]
def crop(path,rect):
 w,h,p=sheet(path);u,v,U,V=rect
 if not 0<=u<U<=w or not 0<=v<V<=h:raise ValueError(('source rectangle',path,rect,w,h))
 rgba=bytes(p[(sy*w+sx)*4+c] for y in range(16) for x in range(16)
  for sx,sy in [(u+(2*x+1)*(U-u)//32,v+(2*y+1)*(V-v)//32)] for c in range(4))
 if rgba not in dedup:
  if len(tiles)>=3136:raise ValueError('atlas bound')
  dedup[rgba]=len(tiles);tiles.append(rgba);recipes.append((path,rect,(w,h)))
 return dedup[rgba]
def faces(path,origin,dims):
 u,v=origin;w,h,d=dims
 # Classic six rectangle cuboid unwrap, order -X,+X,-Y,+Y,-Z,+Z.
 rect=((u,v+d,u+d,v+d+h),(u+d+w,v+d,u+d+w+d,v+d+h),
       (u+d+w,v,u+d+w+w,v+d),(u+d,v,u+d+w,v+d),
       (u+d,v+d,u+d+w,v+d+h),(u+d+w+d,v+d,u+2*d+2*w,v+d+h))
 return tuple(crop(path,r) for r in rect)
def part(path,lo,hi,pivot,group,role,origin,dims=None):
 if dims is None:dims=tuple(b-a for a,b in zip(lo,hi))
 return lo,hi,pivot,group,role,faces(path,origin,dims)
# Role indices head, torso, left/right arm, left/right leg. Swing groups
# head, torso, arm left/right, leg left/right.
def humanoid(path,thin=False,modern=True):
 w=2 if thin else 4
 return [part(path,(-4,24,-4),(4,32,4),(0,24,0),1,0,(0,0)),
 part(path,(-4,12,-2),(4,24,2),(0,12,0),0,1,(16,16)),
 part(path,(-4-w,12,-w//2),(-4,24,w//2),(-4,24,0),2,2,(32,48) if modern else (40,16)),
 part(path,(4,12,-w//2),(4+w,24,w//2),(4,24,0),3,3,(40,16)),
 part(path,(-2-w//2,0,-w//2),(-2+w//2,12,w//2),(-2,12,0),4,4,(16,48) if modern else (0,16)),
 part(path,(2-w//2,0,-w//2),(2+w//2,12,w//2),(2,12,0),5,5,(0,16))]
def creeper(path):
 out=[part(path,(-4,18,-4),(4,26,4),(0,18,0),1,0,(0,0)),
      part(path,(-4,6,-2),(4,18,2),(0,6,0),0,1,(16,16))]
 for j,(x,z) in enumerate(((-2,-4),(2,-4),(-2,4),(2,4))):
  out.append(part(path,(x-2,0,z-2),(x+2,6,z+2),(x,6,z),4+j%2,4+j,(0,16)))
 return out
dims={}
for line in a.dimensions.read_text().splitlines():
 if not line.startswith('VLENTITY\t'):continue
 _,_,name,width,height,*_=line.split('\t');dims[name]=round(float(height)*1000)
models=[
 ('minecraft:player',32,humanoid('player/wide/steve')),
 ('minecraft:zombie',32,humanoid('zombie/zombie')),
 ('minecraft:skeleton',32,humanoid('skeleton/skeleton',True,False)),
 ('minecraft:creeper',26,creeper('creeper/creeper'))]
# Independently composed cuboids with actual owned texture-sheet regions.
# These adult, default-color representations are approximate; variant selection,
# child transforms, special geometry and texture dimensions remain distinct.
def quadruped(path,head,body,leg,head_y,body_y,nominal,origins,snout=None):
 hw,hh,hd=head;bw,bh,bd=body;lw,lh,ld=leg
 ox=(bw//2)-(lw//2);oz=(bd//2)-(ld//2)
 front=-(bd//2)
 out=[part(path,(-hw//2,head_y,front-hd+2),(hw-hw//2,head_y+hh,front+2),
           (0,head_y+hh//2,front+1),1,0,origins[0],head),
      part(path,(-bw//2,body_y,-bd//2),(bw-bw//2,body_y+bh,bd-bd//2),
           (0,body_y,0),0,1,origins[1],(bw,bd,bh))]
 for j,(x,z) in enumerate(((-ox,-oz),(ox,-oz),(-ox,oz),(ox,oz))):
  out.append(part(path,(x-lw//2,0,z-ld//2),(x+lw-lw//2,lh,z+ld-ld//2),
                  (x,lh,z),4+(j in (1,2)),4+j,origins[2],leg))
 if snout:
  sw,sh,sd,uv=snout
  out.append(part(path,(-sw//2,head_y+1,front-hd+2-sd),(sw-sw//2,head_y+1+sh,front-hd+2),
                 (0,head_y+hh//2,front+1),1,8,uv,(sw,sh,sd)))
 return nominal,out
def chicken(path):
 o=[part(path,(-2,9,-7),(2,15,-4),(0,10,-4),1,0,(0,0)),
    part(path,(-3,4,-4),(3,12,3),(0,4,0),0,1,(0,9),(6,7,8)),
    part(path,(-5,5,-3),(-3,9,3),(-3,9,0),2,2,(24,13)),
    part(path,(3,5,-3),(5,9,3),(3,9,0),3,3,(24,13)),
    part(path,(-2,0,-1),(-1,4,2),(-2,4,0),4,4,(26,0),(1,4,3)),
    part(path,(1,0,-1),(2,4,2),(2,4,0),5,5,(26,0),(1,4,3)),
    part(path,(-2,10,-9),(2,12,-7),(0,10,-4),1,6,(14,0))]
 return 15,o
def spider(path):
 o=[part(path,(-4,3,-8),(4,7,0),(0,5,-2),1,0,(32,4)),
    part(path,(-3,2,-1),(3,7,5),(0,5,0),0,1,(0,0)),
    part(path,(-5,1,4),(5,9,14),(0,5,5),0,2,(0,12),(10,8,10))]
 for j in range(4):
  z=-5+j*4
  for side in (-1,1):
   lo=(-7,1,z-1) if side<0 else (3,1,z-1)
   hi=(-3,4,z+1) if side<0 else (7,4,z+1)
   o.append(part(path,lo,hi,(side*3,3,z),4+(j%2),3+2*j+(side>0),(18,0),(11,3,2)))
 return 9,o
def long_humanoid(path):
 o=[part(path,(-4,37,-4),(4,45,4),(0,37,0),1,0,(0,0)),
    part(path,(-4,25,-2),(4,37,2),(0,25,0),0,1,(16,16)),
    part(path,(-6,1,-1),(-4,37,1),(-4,37,0),2,2,(40,16),(2,12,2)),
    part(path,(4,1,-1),(6,37,1),(4,37,0),3,3,(40,16),(2,12,2)),
    part(path,(-3,0,-1),(-1,25,1),(-2,25,0),4,4,(0,16),(2,12,2)),
    part(path,(1,0,-1),(3,25,1),(2,25,0),5,5,(0,16),(2,12,2))]
 return 45,o
def villager(path):
 o=[part(path,(-4,23,-4),(4,33,4),(0,23,0),1,0,(0,0)),
    part(path,(-4,11,-3),(4,23,3),(0,11,0),0,1,(16,20)),
    part(path,(-7,13,-5),(7,17,0),(0,15,0),0,2,(40,20),(8,4,4)),
    part(path,(-4,0,-2),(0,11,2),(-2,11,0),4,4,(0,22),(4,12,4)),
    part(path,(0,0,-2),(4,11,2),(2,11,0),5,5,(0,22),(4,12,4)),
    part(path,(-1,25,-6),(1,29,-4),(0,23,0),1,6,(24,0))]
 return 33,o
def vehicle(path,boat=False):
 # Open hull composed from floor and four walls, avoiding a misleading
 # solid box. Map a representative opaque base panel to each face.
 w,h,d=(7,6,12) if boat else (5,7,7)
 y=1
 out=[]
 for role,(lo,hi) in enumerate([
  ((-w,0,-d),(w,y,d)),((-w,y,-d),(-w+2,h,d)),((w-2,y,-d),(w,h,d)),
  ((-w,y,-d),(w,h,-d+2)),((-w,y,d-2),(w,h,d))]):
  # Bounded sampled panel from source sheet, orientation approximate.
  tile=crop(path,(0,0,8,8))
  out.append((lo,hi,(0,0,0),0,role,(tile,)*6))
 return h,out
def sheep_with_fleece():
 nominal,parts=quadruped('sheep/sheep',(6,6,8),(8,8,16),(4,10,4),14,10,20,((0,0),(28,8),(0,16)))
 # Independently modeled fleece wraps the existing body/limbs. Sample the
 # actual opaque wool regions of the authorized matching sheep sheet.
 fleece=[]
 for index,base in enumerate(parts):
  lo,hi,pivot,group,role,_=base
  if index==0:
   a=(lo[0]-1,lo[1]+2,lo[2]+2);b=(hi[0]+1,hi[1]+1,hi[2]+1);tile=crop('sheep/sheep_wool',(8,0,16,8))
  elif index==1:
   a=tuple(v-1 for v in lo);b=tuple(v+1 for v in hi);tile=crop('sheep/sheep_wool',(40,16,48,24))
  else:
   a=(lo[0]-1,hi[1]-4,lo[2]-1);b=(hi[0]+1,hi[1]+1,hi[2]+1);tile=crop('sheep/sheep_wool',(40,16,48,24))
  fleece.append((a,b,pivot,group,9+index,(tile,)*6))
 return nominal,parts+fleece
def armorstand_frame():
 path='armorstand/armorstand'
 wood=crop(path,(16,32,24,40));platform=crop(path,(24,32,32,40))
 def p(lo,hi,pivot,group,role,tile=wood):return (lo,hi,pivot,group,role,(tile,)*6)
 return 32,[p((-1,24,-1),(1,32,1),(0,24,0),1,0),
            p((-1,12,-1),(1,24,1),(0,12,0),0,1),
            p((-6,12,-1),(-4,24,1),(-4,24,0),2,2),
            p((4,12,-1),(6,24,1),(4,24,0),3,3),
            p((-3,2,-1),(-1,12,1),(-2,12,0),4,4),
            p((1,2,-1),(3,12,1),(2,12,0),5,5),
            p((-6,0,-6),(6,2,6),(0,0,0),0,6,platform),
            p((-6,22,-1),(6,24,1),(0,22,0),0,7),
            p((-4,11,-1),(4,13,1),(0,12,0),0,8)]
def sampled_box(path,lo,hi,pivot,group,role,rect):
 tile=crop(path,rect)
 return lo,hi,pivot,group,role,(tile,)*6
def small_animal(path,kind):
 # Coherent articulated silhouette with local source face regions. Body/ear/tail
 # pieces use sampled opaque texels deliberately (not exact official model UV).
 if kind=='wolf':
  nominal=16;head=((-4,8,-9),(4,16,-3));body=((-3,5,-4),(3,12,8));leg_y=7;w=3;tail=((-1,8,7),(1,12,15));patch=(28,0,36,8);face=(4,0,12,8)
 elif kind=='cat':
  nominal=14;head=((-3,8,-8),(3,14,-3));body=((-3,5,-4),(3,10,7));leg_y=6;w=2;tail=((-1,7,6),(1,10,17));patch=(24,8,32,16);face=(40,4,48,12)
 else:
  nominal=15;head=((-4,8,-10),(4,15,-3));body=((-3,4,-4),(3,10,7));leg_y=6;w=2;tail=((-3,4,6),(3,9,16));patch=(8,8,16,16);face=(32,4,40,12)
 out=[sampled_box(path,*head,(0,head[0][1],-4),1,0,face),
      sampled_box(path,*body,(0,6,0),0,1,patch)]
 for j,(x,z) in enumerate(((-2,-2),(2,-2),(-2,5),(2,5))):
  out.append(sampled_box(path,(x-w//2,0,z-w//2),(x+w-w//2,leg_y,z+w-w//2),(x,leg_y,z),4+(j in (1,2)),4+j,patch))
 out.append(sampled_box(path,*tail,(0,tail[0][1],tail[0][2]),0,8,patch))
 out.append(sampled_box(path,(-3,nominal-1,-8),(-1,nominal+3,-5),(-2,nominal-1,-6),1,9,face))
 out.append(sampled_box(path,(1,nominal-1,-8),(3,nominal+3,-5),(2,nominal-1,-6),1,10,face))
 if kind!='cat':out.append(sampled_box(path,(-2,head[0][1],head[0][2]-3),(2,head[0][1]+3,head[0][2]),(0,head[0][1],-4),1,11,patch))
 if a.appearances and kind in ('wolf','cat'):
  collar='wolf/wolf_collar' if kind=='wolf' else 'cat/cat_collar'
  rect=(28,7,36,8) if kind=='wolf' else (32,6,40,7)
  out.append(sampled_box(collar,(-4,7,-4),(4,9,-2),(0,7,-3),0,12,rect))
 return nominal+3,out
def rabbit_model(path='rabbit/rabbit_brown'):
 patch=(12,0,20,8)
 def q(lo,hi,pivot,group,role,rect=patch):return sampled_box(path,lo,hi,pivot,group,role,rect)
 return 16,[q((-3,7,-5),(3,12,0),(0,7,0),1,0,(12,4,20,12)),
 q((-4,2,-1),(4,8,7),(0,4,1),0,1),
 q((-4,0,2),(0,4,8),(-2,4,4),4,4),q((0,0,2),(4,4,8),(2,4,4),5,5),
 q((-3,0,-3),(-1,6,-1),(-2,6,-2),5,6),q((1,0,-3),(3,6,-1),(2,6,-2),4,7),
 q((-3,11,-4),(-1,16,-2),(-2,11,-3),1,8),q((1,11,-4),(3,16,-2),(2,11,-3),1,9),
 q((-2,4,7),(2,8,10),(0,4,7),0,10)]
def horse_model(path='horse/horse_brown'):
 patch=(8,16,16,24);face=(52,24,60,32)
 def q(lo,hi,pivot,group,role,rect=patch):return sampled_box(path,lo,hi,pivot,group,role,rect)
 out=[q((-4,24,-14),(4,32,-4),(0,24,-5),1,0,face),q((-6,12,-8),(6,24,12),(0,12,0),0,1),
 q((-3,20,-8),(3,30,-2),(0,20,-4),0,8),q((-2,21,10),(2,25,18),(0,21,10),0,9),
 q((-3,30,-9),(-1,35,-6),(-2,30,-7),1,10,face),q((1,30,-9),(3,35,-6),(2,30,-7),1,11,face)]
 for j,(x,z) in enumerate(((-4,-5),(4,-5),(-4,8),(4,8))):out.append(q((x-2,0,z-2),(x+2,14,z+2),(x,14,z),4+(j in (1,2)),4+j))
 return 35,out
def bee_model(path='bee/bee'):
 patch=(12,0,20,8)
 return 12,[part(path,(-5,1,-6),(5,11,6),(0,4,0),0,1,(0,0),(7,7,10)),
 sampled_box(path,(-4,7,-8),(-2,12,-6),(-3,7,-6),1,0,patch),
 sampled_box(path,(2,7,-8),(4,12,-6),(3,7,-6),1,2,patch),
 sampled_box(path,(-12,10,-3),(-5,11,5),(-5,10,0),2,3,(8,18,15,24)),
 sampled_box(path,(5,10,-3),(12,11,5),(5,10,0),3,4,(15,24,22,30))]
def squid_model():
 path='squid/squid';patch=(12,4,20,12)
 out=[sampled_box(path,(-5,10,-5),(5,23,5),(0,10,0),0,0,patch)]
 for j,(x,z) in enumerate(((-4,-4),(0,-5),(4,-4),(5,0),(4,4),(0,5),(-4,4),(-5,0))):
  out.append(sampled_box(path,(x-1,0,z-1),(x+1,11,z+1),(x,11,z),4+j%2,1+j,(48,4,56,12)))
 return 23,out
def golem_model(snow=False):
 path='snow_golem/snow_golem' if snow else 'iron_golem/iron_golem';patch=(8,0,16,8) if snow else (44,0,52,8)
 def q(lo,hi,pivot,group,role,rect=patch):return sampled_box(path,lo,hi,pivot,group,role,rect)
 if snow:
  parts=[part(path,(-4,17,-4),(4,25,4),(0,17,0),1,0,(0,0)),q((-6,8,-6),(6,18,6),(0,8,0),0,1),q((-7,0,-7),(7,9,7),(0,0,0),0,4),q((-13,10,-1),(-5,12,1),(-5,11,0),2,2),q((5,10,-1),(13,12,1),(5,11,0),3,3)]
  if a.appearances:
   side=crop('block/pumpkin_side',(0,0,16,16));top=crop('block/pumpkin_top',(0,0,16,16));front=crop('block/carved_pumpkin',(0,0,16,16))
   parts.append(((-5,16,-5),(5,26,5),(0,17,0),1,8,(side,side,top,top,front,side)))
  return (26 if a.appearances else 25),parts
 return 32,[part(path,(-4,23,-4),(4,32,4),(0,23,0),1,0,(0,0),(8,9,8)),
 q((-9,10,-5),(9,25,5),(0,10,0),0,1),q((-14,3,-3),(-9,23,3),(-9,23,0),2,2),
 q((9,3,-3),(14,23,3),(9,23,0),3,3),q((-7,0,-3),(-1,12,3),(-4,12,0),4,4),
 q((1,0,-3),(7,12,3),(4,12,0),5,5)]
def slime_model():
 path='slime/slime'
 return 16,[part(path,(-5,3,-5),(5,13,5),(0,3,0),0,0,(0,16),(6,6,6)),
 part(path,(-8,0,-8),(8,16,8),(0,0,0),0,1,(0,0),(8,8,8))]
if a.complete_entity_families and not a.family_variants:raise ValueError('complete families require family variants')
if a.family_variants and not a.families:raise ValueError('family variants require families')
if a.families and not a.gear2:raise ValueError('families require gear2 recipe')
if a.gear2 and not a.appearances:raise ValueError('gear2 requires appearance recipe')
if a.appearances and not a.fauna:raise ValueError('appearances require fauna recipe')
if a.fauna and not a.variants:raise ValueError('fauna requires variant recipe')
if a.variants and not a.expanded:raise ValueError('variants require expanded base')
if a.expanded:
 extras=[
 ('cow',quadruped('cow/cow_temperate',(8,8,6),(10,8,16),(4,8,4),13,8,23,((0,0),(18,4),(0,16)))),
 ('pig',quadruped('pig/pig_temperate',(8,8,8),(10,8,16),(4,6,4),9,6,17,((0,0),(28,8),(0,16)),(4,3,1,(16,16)))),
 ('sheep',sheep_with_fleece() if a.variants else quadruped('sheep/sheep',(6,6,8),(8,8,16),(4,10,4),14,10,20,((0,0),(28,8),(0,16)))),
 ('chicken',chicken('chicken/chicken_temperate')),
 ('spider',spider('spider/spider')),
 ('enderman',long_humanoid('enderman/enderman')),
 ('villager',villager('villager/villager')),
 ('armor_stand',armorstand_frame() if a.variants else (32,humanoid('armorstand/armorstand',True,False))),
 ('minecart',vehicle('minecart/minecart')),
 ('oak_boat',vehicle('boat/oak',True)),
 ('husk',(32,humanoid('zombie/husk'))),
 ('stray',(32,humanoid('skeleton/stray',True,False))),
 ]
 if a.variants:
  for variant in ('cold','warm'):
   extras.extend([
    ('cow_'+variant,quadruped('cow/cow_'+variant,(8,8,6),(10,8,16),(4,8,4),13,8,23,((0,0),(18,4),(0,16)))),
    ('pig_'+variant,quadruped('pig/pig_'+variant,(8,8,8),(10,8,16),(4,6,4),9,6,17,((0,0),(28,8),(0,16)),(4,3,1,(16,16)))),
    ('chicken_'+variant,chicken('chicken/chicken_'+variant))
   ])
 if a.fauna:
  extras.extend([('wolf',small_animal('wolf/wolf','wolf')),('cat',small_animal('cat/cat_tabby','cat')),('fox',small_animal('fox/fox','fox')),
   ('rabbit',rabbit_model()),('horse',horse_model()),('bee',bee_model()),('squid',squid_model()),
   ('iron_golem',golem_model()),('snow_golem',golem_model(True)),('slime',slime_model())])
 if a.appearances:
  for variant in ('ashen','black','chestnut','rusty','snowy','spotted','striped','woods'):
   extras.append(('wolf_'+variant,small_animal('wolf/wolf_'+variant,'wolf')))
  for variant in ('all_black','black','british_shorthair','calico','jellie','persian','ragdoll','red','siamese','white'):
   extras.append(('cat_'+variant,small_animal('cat/cat_'+variant,'cat')))
  extras.append(('fox_snow',small_animal('fox/fox_snow','fox')))
  for variant in ('white','black','white_splotched','gold','salt','caerbannog'):
   extras.append(('rabbit_'+variant,rabbit_model('rabbit/rabbit_'+variant)))
  for variant in ('white','creamy','chestnut','black','gray','darkbrown'):
   extras.append(('horse_'+variant,horse_model('horse/horse_'+variant)))
  extras.append(('bee_nectar',bee_model('bee/bee_nectar')))
 if a.families:
  from actor_model_families import build_family_models
  extras.extend(build_family_models(sheet,crop,part,humanoid,villager,quadruped,spider,horse_model,small_animal,a.family_variants,a.complete_entity_families))
 for key,(height,parts) in extras:models.append(('minecraft:'+key,height,parts))
item_registry=json.loads(a.registries.read_text())['minecraft:item']['entries']
gear=[]
# Actual armor sheets, fixed independent cuboid layers on humanoid. Leather
# default/metadata tint omitted; known copper/metal/chainmail only.
for material in ('chainmail','copper','diamond','gold','iron','netherite')+(('leather',) if a.gear2 else ()):
 for suffix,slot,roles,layer in [('helmet',5,[0],'humanoid'),('chestplate',4,[1,2,3],'humanoid'),('leggings',3,[1,4,5],'humanoid_leggings'),('boots',2,[4,5],'humanoid')]:
  key='minecraft:'+('golden' if material=='gold' else material)+'_'+suffix
  if key not in item_registry:continue
  path='equipment/'+layer+'/'+material
  uv={0:((0,0),(8,8,8)),1:((16,16),(8,12,4)),2:((40,16),(4,12,4)),3:((40,16),(4,12,4)),4:((0,16),(4,12,4)),5:((0,16),(4,12,4))}
  dyeable=material=='leather'
  overlays=[(role,faces(path,*uv[role]),faces(path+'_overlay',*uv[role]) if dyeable else None) for role in roles]
  default_tint=(json.loads(z.read('assets/minecraft/equipment/leather.json'))['layers'][layer][0]['dyeable']['color_when_undyed']&0xffffff) if dyeable else 0
  gear.append((item_registry[key]['protocol_id'],slot,1 if dyeable else 0,default_tint,overlays))
if a.gear2:
 gear.append((item_registry['minecraft:turtle_helmet']['protocol_id'],5,0,0,
              [(0,faces('equipment/humanoid/turtle_scute',(0,0),(8,8,8)),None)]))
 wing=faces('equipment/wings/elytra',(22,0),(10,20,2))
 gear.append((item_registry['minecraft:elytra']['protocol_id'],4,2,0,[(6,wing,None),(7,wing,None)]))
def name(s):
 b=s.encode('ascii');return bytes([len(b)])+b
data=bytearray((b'VAE2' if a.gear2 else b'VAE1')+struct.pack('<IBBH',a.protocol,len(models),len(gear),len(tiles)))
for n,height,parts in models:
 base=n.removesuffix('_cold').removesuffix('_warm')
 if base not in dims:
  base=next((x for x in ('minecraft:wolf','minecraft:cat','minecraft:fox','minecraft:rabbit','minecraft:horse','minecraft:bee','minecraft:frog','minecraft:axolotl','minecraft:llama','minecraft:trader_llama','minecraft:parrot','minecraft:mooshroom','minecraft:copper_golem','minecraft:panda','minecraft:zombie_nautilus') if n.startswith(x+'_')),base)
 data+=name(n)+struct.pack('<HBB',dims[base],height,len(parts))
 for lo,hi,pivot,group,role,face in parts:data+=struct.pack('<9bBB6H',*(lo+hi+pivot),group,role,*face)
for item,slot,flags,default_tint,overlays in sorted(gear):
 data+=struct.pack('<IBB',item,slot,len(overlays))
 if a.gear2:
  data+=struct.pack('<B',flags)
  if flags==1:data+=struct.pack('<I',default_tint)
 for role,face,second in overlays:
  data+=struct.pack('<B6H',role,*face)
  if second is not None:data+=struct.pack('<6H',*second)
if a.emit_native_recipe:
 # This is our own geometry serialization and factual registry identifiers;
 # the generated recipe intentionally excludes all owner texture pixels.
 if not a.expanded:raise ValueError('native recipe must include expanded models')
 with a.emit_native_recipe.open('w') as f:
  f.write('// Generated by project_actor_skins.py --expanded --emit-native-recipe.\n')
  f.write('// Independently authored geometry, registry IDs, and texture crop references only. No asset bytes.\n')
  f.write('static constexpr uint8_t actor_layout_779[]={\n')
  for i in range(0,len(data),24):f.write(' '+','.join(str(n) for n in data[i:i+24])+',\n')
  f.write('};\nstatic constexpr ActorCrop actor_crops_779[]={\n')
  for path,(x,y,X,Y),(w,h) in recipes:f.write(' {"'+path+'",'+','.join(str(n) for n in (x,y,X,Y,w,h))+'},\n')
  f.write('};\n')
data+=b''.join(tiles)
with os.fdopen(os.open(a.output,os.O_WRONLY|os.O_CREAT|os.O_EXCL,0o600),'wb') as f:f.write(data)
print('models',len(models),'exact armor IDs',len(gear),'tiles',len(tiles),'bytes',len(data))
