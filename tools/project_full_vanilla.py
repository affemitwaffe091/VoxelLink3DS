#!/usr/bin/env python3
"""Independent bounded static Java material projector for owner's local assets.
No downloads. Output private binary, not a distributable asset pack.
"""
import argparse,collections,hashlib,json,pathlib,re,struct,zipfile,zlib,math
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('archive',type=pathlib.Path);p.add_argument('blocks',type=pathlib.Path);p.add_argument('output',type=pathlib.Path)
p.add_argument('--tile-map',type=pathlib.Path);p.add_argument('--oracle',type=pathlib.Path);p.add_argument('--fluid-animation',type=pathlib.Path);p.add_argument('--protocol',type=int,required=True);p.add_argument('--authorized',action='store_true',required=True)
a=p.parse_args()
if a.archive.stat().st_size>64<<20 or a.blocks.stat().st_size>64<<20:raise SystemExit('input bound')
D=('west','east','down','up','north','south')
class Unsupported(Exception):pass
def rid(s):
 if not isinstance(s,str):raise Unsupported('typed resource')
 s=s.removeprefix('minecraft:')
 if not re.fullmatch(r'[a-z0-9._/-]+',s) or any(t in ('','.','..') for t in s.split('/')):raise Unsupported('resource namespace')
 return s
def png(data,generic=False):
 if data[:8]!=b'\x89PNG\r\n\x1a\n':raise Unsupported('PNG signature')
 pos=8;chunks={};compressed=[]
 while pos+12<=len(data):
  n=struct.unpack_from('>I',data,pos)[0];tag=data[pos+4:pos+8];b=data[pos+8:pos+8+n]
  if pos+12+n>len(data) or zlib.crc32(tag+b)!=struct.unpack_from('>I',data,pos+8+n)[0]:raise Unsupported('PNG CRC')
  pos+=n+12
  if tag==b'IDAT':compressed.append(b)
  else:chunks[tag]=b
  if tag==b'IEND':break
 w,h,depth,t,comp,filt,inter=struct.unpack('>2I5B',chunks[b'IHDR'])
 if comp or filt or inter or (not generic and (w!=16 or h%16 or not 1<=h//16<=64)) or (generic and (not 1<=w<=256 or not 1<=h<=256)):raise Unsupported('texture dimensions or format')
 nc={0:1,2:3,3:1,4:2,6:4}.get(t,0)
 if not nc or depth not in (1,2,4,8) or (depth!=8 and t not in (0,3)):raise Unsupported('PNG format')
 stride=(w*nc*depth+7)//8;bpp=max(1,(nc*depth+7)//8)
 dec=zlib.decompressobj();raw=dec.decompress(b''.join(compressed),(stride+1)*h+1)
 if len(raw)!=(stride+1)*h or not dec.eof or dec.unused_data or dec.unconsumed_tail:raise Unsupported('PNG size')
 prev=[0]*stride;out=bytearray();pal=chunks.get(b'PLTE',b'');tr=chunks.get(b'tRNS',b'')
 for y in range(h):
  row=list(raw[y*(stride+1)+1:(y+1)*(stride+1)]);f=raw[y*(stride+1)]
  if f>4:raise Unsupported('PNG filter')
  for i in range(stride):
   x=row[i-bpp] if i>=bpp else 0;v=prev[i];q=prev[i-bpp] if i>=bpp else 0
   pred=x+v-q;pa,pb,pc=abs(pred-x),abs(pred-v),abs(pred-q)
   row[i]=(row[i]+(0,x,v,(x+v)//2,x if pa<=pb and pa<=pc else v if pb<=pc else q)[f])&255
  prev=row
  for x in range(w):
   if depth<8:
    v=(row[x*depth//8]>>(8-depth-(x*depth)%8))&((1<<depth)-1)
    px=[v]
   else:px=row[x*nc:(x+1)*nc]
   if t==3:
    i=px[0];rgb=pal[i*3:i*3+3]
    if len(rgb)!=3:raise Unsupported('palette')
    out+=rgb+bytes([tr[i] if i<len(tr) else 255])
   elif t==6:out+=bytes(px)
   elif t==2:out+=bytes(px+[0 if len(tr)==6 and tuple(px)==struct.unpack('>3H',tr) else 255])
   elif t==4:out+=bytes([px[0]]*3+[px[1]])
   else:
    v=px[0]*255//((1<<depth)-1);out+=bytes([v,v,v,0 if len(tr)==2 and px[0]==struct.unpack('>H',tr)[0] else 255])
 return (w,h,bytes(out)) if generic else (h//16,bytes(out))

Z=zipfile.ZipFile(a.archive);names=set(Z.namelist());cache={};tiles=[bytes([255,0,255,255])*256];tilemap={};animated=0
def read(n):
 if n not in names:raise Unsupported('missing asset')
 i=Z.getinfo(n)
 if i.file_size>1<<20:raise Unsupported('entry bound')
 return Z.read(i)
def obj(path):return json.loads(read(path))
def model(name):
 name=rid(name)
 if name in cache:return cache[name]
 chain=[];current=name
 while current not in cache:
  if current in chain or len(chain)>32:raise Unsupported('parent loop')
  chain.append(current)
  m=obj('assets/minecraft/models/'+current+'.json')
  if 'parent' not in m:break
  current=rid(m['parent'])
 inherited=cache.get(current,({},None))
 # If stopped at root, root is still in chain and is processed.
 textures,elements=inherited
 for ident in reversed(chain):
  m=obj('assets/minecraft/models/'+ident+'.json')
  textures={**textures,**m.get('textures',{})}
  if 'elements' in m:elements=m['elements']
  cache[ident]=(textures,elements)
 return cache[name]
def texref(v,t):
 force=False;seen=set()
 while True:
  if isinstance(v,dict):
   if set(v)!={'sprite','force_translucent'} or type(v['force_translucent']) is not bool:raise Unsupported('typed sprite')
   force|=v['force_translucent'];v=v['sprite']
  if isinstance(v,str) and v.startswith('#'):
   if v in seen or len(seen)>32 or v[1:] not in t:raise Unsupported('texture alias')
   seen.add(v);v=t[v[1:]]
  else:return rid(v),force
def tile(path):
 global animated
 if path in tilemap:return tilemap[path]
 data=read('assets/minecraft/textures/'+path+'.png')
 try:n,rgba=png(data)
 except Unsupported as exc:raise Unsupported(str(exc)+': '+path) from exc
 idx=0
 if n>1:
  m=obj('assets/minecraft/textures/'+path+'.png.mcmeta').get('animation',{})
  seq=m.get('frames');idx=0 if not seq else seq[0] if type(seq[0]) is int else seq[0]['index']
  if not 0<=idx<n:raise Unsupported('animation timing')
  animated+=1
 if len(tiles)>=3136:raise Unsupported('atlas capacity')
 frame=rgba[idx*1024:(idx+1)*1024];id=len(tiles);tiles.append(frame)
 alphas=frame[3::4];alpha=2 if any(0<x<255 for x in alphas) else 1 if 0 in alphas else 0
 tilemap[path]=(id,alpha);return id,alpha
sheet_cache={};sheet_tiles={}
def face_tile(path,rect):
 data=read('assets/minecraft/textures/'+path+'.png')
 w,h=struct.unpack_from('>2I',data,16)
 meta='assets/minecraft/textures/'+path+'.png.mcmeta'
 if w==16 and (h==16 or meta in names):return (*tile(path),rect,False)
 if meta in names and obj(meta).get('animation'):raise Unsupported('animated nonstandard texture')
 if path not in sheet_cache:sheet_cache[path]=png(data,generic=True)
 w,h,rgba=sheet_cache[path]
 key=(path,tuple(rect))
 if key not in sheet_tiles:
  # Source model UV units normalize against sprite width and height.
  # Preserve only this face's local texture region in one fixed 16px tile.
  # Different resolutions or fractional region edges are explicitly approximate.
  if len(tiles)>=3136:raise Unsupported('atlas capacity')
  u0,v0,u1,v1=rect;out=bytearray()
  for y in range(16):
   sy=min(h-1,max(0,int((v0+(v1-v0)*(y+.5)/16)*h/16)))
   for x in range(16):
    sx=min(w-1,max(0,int((u0+(u1-u0)*(x+.5)/16)*w/16)))
    out+=rgba[4*(sy*w+sx):4*(sy*w+sx+1)]
  id=len(tiles);tiles.append(bytes(out));alphas=out[3::4]
  alpha=2 if any(0<x<255 for x in alphas) else 1 if 0 in alphas else 0
  sheet_tiles[key]=(id,alpha)
 return (*sheet_tiles[key],(0,0,16,16),True)
def matches(k,props):
 return not k or all(props.get(a)==b for a,b in (q.split('=',1) for q in k.split(',')))
def condition(c,props):
 if not isinstance(c,dict):raise Unsupported('multipart condition')
 if 'OR' in c:return any(condition(t,props) for t in c['OR'])
 if 'AND' in c:return all(condition(t,props) for t in c['AND'])
 return all(props.get(k) in str(v).split('|') for k,v in c.items())
def pick(v):
 if isinstance(v,list):
  if not v:raise Unsupported('empty weighted')
  return v[0],True
 return v,False
# Model element coordinates are integer sixteenths. Exact rotation around
# block center for cardinal x/y variants; unsupported arbitrary model rotations
# and uvlock remain diagnostic. Geometry faces include UV corner permutation.
def rotate(p,x,y,z=0):
 X,Y,Z=[v-8 for v in p]
 for _ in range((x//90)%4):Y,Z=Z,-Y
 for _ in range((y//90)%4):X,Z=-Z,X
 for _ in range((z//90)%4):X,Y=Y,-X
 return X+8,Y+8,Z+8
def face_points(lo,hi,axis,dir):
 u=(axis+1)%3;v=(axis+2)%3;q=[]
 for a,b in ((0,0),(1,0),(1,1),(0,1)):
  r=[0]*3;r[axis]=hi[axis] if dir>0 else lo[axis];r[u]=(hi if a else lo)[u];r[v]=(hi if b else lo)[v];q.append(tuple(r))
 return q
def uvpoint(face,p):
 x,y,z=p
 return ((z,16-y),(16-z,16-y),(x,16-z),(x,z),(16-x,16-y),(x,16-y))[face]
def make_element(e,t,x,y,uvlock,z=0):
 rotation=e.get('rotation')
 turned=False;rotated_pts=[None]*6;sheet_used=False
 if rotation:
  if not isinstance(rotation,dict) or set(rotation)-{'origin','axis','angle','rescale','x','y','z'}:raise Unsupported('element rotation schema')
  org=rotation.get('origin')
  if not isinstance(org,list) or len(org)!=3 or any(type(v) not in (int,float) or not math.isfinite(v) or not -16<=v<=32 for v in org):raise Unsupported('element rotation bounds')
  rescale=rotation.get('rescale',False)
  if type(rescale)!=bool:raise Unsupported('element rescale')
  # Minecraft Java 1.21.11 release notes define element Euler order X/Y/Z.
  # Legacy axis/angle takes precedence when both notations occur.
  if 'axis' in rotation or 'angle' in rotation:
   ang=rotation.get('angle');ax0=rotation.get('axis')
   if not isinstance(ax0,str) or len(ax0)!=1 or ax0 not in 'xyz' or type(ang) not in (int,float):raise Unsupported('element legacy rotation')
   angles=[0,0,0];angles['xyz'.index(ax0)]=ang
   if rescale and abs(ang) not in (0,22.5,45):raise Unsupported('element rescale')
  else:
   if rescale:raise Unsupported('Euler rescale')
   angles=[rotation.get(axis,0) for axis in 'xyz']
  if any(type(ang) not in (int,float) or not math.isfinite(ang) or abs(ang)>360 for ang in angles):raise Unsupported('element rotation bounds')
  turned=any(angles)
  trig=[(math.cos(math.radians(ang)),math.sin(math.radians(ang))) for ang in angles]
  def model_turn(q):
   p=[q[i]-org[i] for i in range(3)]
   for ax,(cos,sin) in enumerate(trig):
    if not angles[ax]:continue
    u0=(ax+1)%3;v0=(ax+2)%3;u=p[u0];v=p[v0];scale=1/cos if rescale else 1
    p[u0]=scale*(u*cos-v*sin);p[v0]=scale*(u*sin+v*cos)
   return rotate([p[i]+org[i] for i in range(3)],x,y,z)
 shade=e.get('shade',True)
 if type(shade) is not bool:raise Unsupported('element shade')
 lo,hi=e['from'],e['to']
 if len(lo)!=3 or len(hi)!=3 or any(type(v) not in (int,float) or not math.isfinite(v) or not -16<=v<=32 for v in lo+hi) or any(a>b for a,b in zip(lo,hi)) or sum(a==b for a,b in zip(lo,hi))>1:raise Unsupported('position precision/outside model')
 corners=[rotate((X,Y,Z),x,y,z) for X in (lo[0],hi[0]) for Y in (lo[1],hi[1]) for Z in (lo[2],hi[2])]
 nl=tuple(min(q[i] for q in corners) for i in range(3));nh=tuple(max(q[i] for q in corners) for i in range(3))
 result=[None]*6
 for face,fd in e['faces'].items():
  old=D.index(face);axis=old//2;dir=1 if old%2 else -1
  if any(lo[i]==hi[i] for i in range(3) if i!=axis):continue # zero-area face contributes no triangles
  pts=face_points(lo,hi,axis,dir);trans=[rotate(q,x,y,z) for q in pts]
  # Find transformed normal via rotated inward/outward probe.
  v=[8]*3;v[axis]+=dir;r=rotate(v,x,y,z);ax=next(i for i in range(3) if r[i]!=8);sgn=1 if r[ax]>8 else -1;new=ax*2+(sgn>0)
  canonical=face_points(nl,nh,ax,sgn)
  uv=[uvpoint(old,p) for p in pts];umin=min(q[0] for q in uv);umax=max(q[0] for q in uv);vmin=min(q[1] for q in uv);vmax=max(q[1] for q in uv)
  rect=fd.get('uv',[umin,vmin,umax,vmax])
  if len(rect)!=4 or any(type(n) not in (int,float) or not math.isfinite(n) or not 0<=n<=16 for n in rect) or rect[0]==rect[2] or rect[1]==rect[3]:raise Unsupported('UV precision')
  flipu=rect[0]>rect[2];flipv=rect[1]>rect[3]
  rect=[min(rect[0],rect[2]),min(rect[1],rect[3]),max(rect[0],rect[2]),max(rect[1],rect[3])]
  if uvlock:
   uv=[uvpoint(new,p) for p in canonical]
   umin=min(q[0] for q in uv);umax=max(q[0] for q in uv);vmin=min(q[1] for q in uv);vmax=max(q[1] for q in uv)
  rot=fd.get('rotation',0)
  if type(rot) is not int or rot%90:raise Unsupported('UV rotation')
  code=0
  for i,q in enumerate(canonical):
   oldidx=i if uvlock else trans.index(q);u,v=uv[oldidx]
   if flipu:u=umax+umin-u
   if flipv:v=vmax+vmin-v
   # Runtime corners: bottom-left,bottom-right,top-right,top-left in image coordinates.
   left=abs(u-umin)<=abs(u-umax);bottom=abs(v-vmax)<=abs(v-vmin)
   k=(0 if left else 1) if bottom else (3 if left else 2)
   k=(k+rot//90)%4;code|=k<<(2*i)
  tx,force=texref(fd['texture'],t);tid,alpha,rect,sheet=face_tile(tx,rect);alpha=2 if force else alpha;sheet_used|=sheet
  tint=fd.get('tintindex',-1)
  if type(tint) is not int or (tint not in (-1,0) and not (tint==1 and fd['texture']=='#stem' and tx in ('block/pink_petals_stem','block/wildflowers_stem'))):raise Unsupported('tint index')
  cull=not turned and fd.get('cullface')==face and (nl[ax] if sgn<0 else nh[ax])==(0 if sgn<0 else 16)
  result[new]=(tid,*(round(v*16) for v in rect),code,int(cull),alpha,int(tint>=0))
  if turned:
   pts4=tuple(tuple(round(v*16) for v in model_turn(pts[trans.index(q)])) for q in canonical)
   if any(not -256<=v<=512 for q in pts4 for v in q):raise Unsupported('rotated position outside bounds')
   rotated_pts[new]=pts4
 if not any(result):raise Unsupported("empty plane")
 return tuple(round(v*16) for v in nl),tuple(round(v*16) for v in nh),tuple(result),shade,tuple(rotated_pts) if turned else (),sheet_used
# Dynamic block-entity chest models have no cuboids in resource JSON.
# This independently written static closed-chest approximation deliberately
# uses only the owner's original entity texture sheets. No BE animation or
# exact game-engine model is asserted.
chests={'chest':'normal','trapped_chest':'trapped','ender_chest':'ender',
        'copper_chest':'copper','exposed_copper_chest':'copper_exposed',
        'weathered_copper_chest':'copper_weathered','oxidized_copper_chest':'copper_oxidized'}
def static_chest(block,props):
 tex=chests[block.removeprefix('waxed_')]
 facing=props.get('facing');kind=props.get('type','single')
 if facing not in ('north','east','south','west') or kind not in ('single','left','right'):raise Unsupported('chest state')
 if kind!='single':tex+='_'+kind
 tex='entity/chest/'+tex
 y=('north','east','south','west').index(facing)*90
 x0,x1=(1,15) if kind=='single' else (1,16) if kind=='left' else (0,15)
 def box(lo,hi,tx,ty):
  w,h,d=[hi[i]-lo[i] for i in range(3)]
  # Standard unfolded box mapping into the 64x64 sheet. Texture projection is
  # an approximation for this independently modeled static closed container.
  uv=((tx,ty+d,tx+d,ty+d+h),(tx+d+w,ty+d,tx+d+w+d,ty+d+h),
      (tx+d+w,ty,tx+d+w+w,ty+d),(tx+d,ty,tx+d+w,ty+d),
      (tx+d,ty+d,tx+d+w,ty+d+h),(tx+d+w+d,ty+d,tx+2*d+2*w,ty+d+h))
  return make_element({'from':lo,'to':hi,'faces':{f:{'texture':tex,'uv':[v/4 for v in bounds]} for f,bounds in zip(D,uv)},'shade':True},{},0,y,False)
 elems=[box([x0,0,1],[x1,10,15],0,19),box([x0,10,1],[x1,15,15],0,0)]
 # Half chests receive a half-width latch next to their shared seam.
 lx0,lx1=(7,9) if kind=='single' else (15,16) if kind=='left' else (0,1)
 elems.append(box([lx0,8,0],[lx1,12,1],0,0))
 return (1|8,tuple(elems)),False,False

# Static visual proxy, not Minecraft's dynamic banner renderer. Dye tint
# is derived from the exact locally supplied matching wool tile's RGB mean.
# Actual block-entity pattern/animation is intentionally not fabricated.
banner_colors={'white','orange','magenta','light_blue','yellow','lime','pink','gray','light_gray','cyan','purple','blue','brown','green','red','black'}
banner_tints={}
def static_banner(block,props):
 wall=block.endswith('_wall_banner')
 dye=block.removesuffix('_wall_banner' if wall else '_banner')
 if dye not in banner_colors:raise Unsupported('banner dye')
 if wall:
  facing=props.get('facing')
  if facing not in ('north','east','south','west'):raise Unsupported('banner facing')
  y=('north','east','south','west').index(facing)*90;rot=None
 else:
  angle=int(props.get('rotation','-1'))
  if not 0<=angle<16:raise Unsupported('banner angle')
  y=0;rot={'axis':'y','angle':-angle*22.5,'origin':[8,8,8]}
 tex='entity/banner/banner_base'
 def box(lo,hi,uv,turn):
  e={'from':lo,'to':hi,'faces':{f:{'texture':tex,'uv':uv} for f in D},'shade':True}
  if turn:e['rotation']=turn
  return make_element(e,{},0,y,False)
 cloth=box([2,-16,14] if wall else [2,0,7],[14,15,15] if wall else [14,31,8],[.25,.25,5.25,10.25],rot)
 _,rgba=png(read('assets/minecraft/textures/block/'+dye+'_wool.png'))
 rgb=[sum(rgba[c::4])//256 for c in range(3)]
 def tint_face(f):
  if not f:return f
  key=(dye,f[0])
  if key not in banner_tints:
   if len(tiles)>=3136:raise Unsupported('atlas capacity')
   old=tiles[f[0]];ret=bytearray(old)
   for i in range(0,len(ret),4):
    for c in range(3):ret[i+c]=(ret[i+c]*rgb[c]+127)//255
   banner_tints[key]=len(tiles);tiles.append(bytes(ret))
  return (banner_tints[key],)+f[1:]
 cloth=cloth[:2]+(tuple(tint_face(f) for f in cloth[2]),)+cloth[3:]
 # Top crossbar and optional standing pole have their own uncolored sheet
 # crop. Positions are bounded independent proxies, not engine model data.
 bar=box([1,14,13] if wall else [1,30,6],[15,16,16] if wall else [15,32,9],[11,0,16,.5],rot)
 elems=[cloth,bar]
 if not wall:elems.append(box([7,0,7],[9,32,9],[11,1,12,8],rot))
 return (1|8,tuple(elems)),False,False

# Static closed shulker boxes: original local entity sheets, independent
# base/lid cuboids, no opening animation or exact engine mesh assertion.
def static_shulker(block,props):
 color=block.removesuffix('_shulker_box') if block!='shulker_box' else ''
 if color and color not in banner_colors:raise Unsupported('shulker color')
 face=props.get('facing')
 rotations={'up':(0,0),'down':(180,0),'north':(90,0),'south':(270,0),'east':(90,90),'west':(270,90)}
 if face not in rotations:raise Unsupported('shulker facing')
 x,y=rotations[face];tex='entity/shulker/shulker'+('_'+color if color else '')
 def box(lo,hi,tx,ty):
  w,h,d=[hi[i]-lo[i] for i in range(3)]
  uv=((tx,ty+d,tx+d,ty+d+h),(tx+d+w,ty+d,tx+d+w+d,ty+d+h),
      (tx+d+w,ty,tx+d+w+w,ty+d),(tx+d,ty,tx+d+w,ty+d),
      (tx+d,ty+d,tx+d+w,ty+d+h),(tx+d+w+d,ty+d,tx+2*d+2*w,ty+d+h))
  return make_element({'from':lo,'to':hi,'faces':{f:{'texture':tex,'uv':[v/4 for v in bounds]} for f,bounds in zip(D,uv)},'shade':True},{},x,y,False)
 return (1|8,(box([0,0,0],[16,8,16],0,28),box([0,8,0],[16,16,16],0,0))),False,False

# Common mob heads: visible static canonical head texture region, approximate
# mesh only. Player skins and piglin/dragon articulated heads remain held.
heads={'skeleton_skull':'entity/skeleton/skeleton','wither_skeleton_skull':'entity/skeleton/wither_skeleton',
       'creeper_head':'entity/creeper/creeper','zombie_head':'entity/zombie/zombie'}
def static_head(block,props):
 wall='_wall_' in block
 tex=heads[block.replace('_wall_','_')]
 raw=read('assets/minecraft/textures/'+tex+'.png');w,h=struct.unpack_from('>2I',raw,16)
 if w!=64 or h not in (32,64):raise Unsupported('head texture bounds')
 if wall:
  facing=props.get('facing')
  if facing not in ('north','east','south','west'):raise Unsupported('head facing')
  y=('north','east','south','west').index(facing)*90;rot=None
 else:
  angle=int(props.get('rotation','-1'))
  if not 0<=angle<16:raise Unsupported('head angle')
  y=0;rot={'axis':'y','angle':180-angle*22.5,'origin':[8,4,8]}
 # Source uses the familiar 8x8x8 head box unwrap, fixed normalized UV.
 uv=((0,8,8,16),(16,8,24,16),(16,0,24,8),(8,0,16,8),(8,8,16,16),(24,8,32,16))
 faces={f:{'texture':tex,'uv':[b[0]*16/w,b[1]*16/h,b[2]*16/w,b[3]*16/h]} for f,b in zip(D,uv)}
 e={'from':[4,4,8] if wall else [4,0,4],'to':[12,12,16] if wall else [12,8,12],'faces':faces}
 if rot:e['rotation']=rot
 return (1|8,(make_element(e,{},0,y,False),)),False,False

def resolve(block,props):
 if block.replace('_wall_','_') in heads:return static_head(block,props)
 if block=='shulker_box' or (block.endswith('_shulker_box') and block.removesuffix('_shulker_box') in banner_colors):return static_shulker(block,props)

 if block.removeprefix('waxed_') in chests:return static_chest(block,props)
 if block.endswith('_banner') and block.removesuffix('_wall_banner' if block.endswith('_wall_banner') else '_banner') in banner_colors:return static_banner(block,props)
 if block in ('water','lava'):
  # Bounded static fluid-level representation. The first actual animated
  # sprite frame is retained. Neighbor-dependent corner heights, flow UVs
  # and waterlogging are intentionally not claimed here.
  level=int(props.get('level','0'))
  if not 0<=level<=15:raise Unsupported('fluid level')
  tid,alpha=tile('block/'+block+'_still')
  height=16 if level>=8 else max(2,14-2*level)
  faces=[]
  for i in range(6):
   uv=(0,0,16,16) if i in (2,3) else (0,16-height,16,16)
   faces.append((tid,*(v*16 for v in uv),0xe4,2*int(i!=3 or height==16),2 if block=='water' else alpha,2 if block=='water' else 0))
  return (1,(((0,0,0),(256,height*16,256),tuple(faces),True,(),False),)),False,False
 data=obj('assets/minecraft/blockstates/'+block+'.json')
 chosen=[];weighted=False;multi=False
 if 'variants'in data:
  vs=[v for k,v in data['variants'].items() if matches(k,props)]
  if len(vs)!=1:raise Unsupported('variant ambiguous/missing')
  v,b=pick(vs[0]);chosen.append(v);weighted|=b
 elif 'multipart'in data:
  multi=True
  for part in data['multipart']:
   if 'when' not in part or condition(part['when'],props):
    v,b=pick(part['apply']);chosen.append(v);weighted|=b
 else:raise Unsupported('blockstate schema')
 if not chosen:
  if multi:return (16,()),False,True
  raise Unsupported('empty multipart')
 elems=[]
 for v in chosen:
  x,y,z=v.get('x',0),v.get('y',0),v.get('z',0)
  if any(type(r)!=int or r not in (0,90,180,270) for r in (x,y,z)) or type(v.get('uvlock',False)) is not bool:raise Unsupported('variant rotation/uvlock')
  t,e=model(v['model'])
  if not e:raise Unsupported('model has no elements')
  elems.extend(make_element(q,t,x,y,v.get("uvlock",False),z) for q in e)
  if len(elems)>64:raise Unsupported('element count')
 # Material flags: exact full opaque cube only occludes; blended per-face
 # classifications preserved for explicit geometry.
 cube=len(elems)==1 and elems[0][0]==(0,0,0) and elems[0][1]==(256,256,256) and all(elems[0][2]) and elems[0][3] and not elems[0][4] and all(f[1:5]==(0,0,256,256) and f[6] for f in elems[0][2])
 opaque=cube and all(f[7]==0 for f in elems[0][2])
 return (1|2*opaque|4*cube,tuple(elems)),weighted,multi

report=json.load(a.blocks.open());states={};materials=[(1,()),(0,())];ids={};reason=collections.Counter();weighted=multi=bound=0;city={};rotated=overhang=sheet_states=dynamic_approx=invisible_models=0
for name,block in report.items():
 base=rid(name)
 for state in block['states']:
  id=state['id'];props=state.get('properties',{})
  if id in states or not 0<=id<65536:raise SystemExit('state ID bounds')
  if base in ('air','cave_air','void_air'):states[id]=1;continue
  try:
   mat,w,m=resolve(base,props)
   if mat not in ids:
    if len(materials)>=65535:raise Unsupported('material table full')
    ids[mat]=len(materials);materials.append(mat)
   states[id]=ids[mat];bound+=1;weighted+=w;multi+=m;dynamic_approx+=bool(mat[0]&8);invisible_models+=bool(mat[0]&16)
   rotated+=any(e[4] for e in mat[1]);sheet_states+=any(e[5] for e in mat[1]);overhang+=any(any(v<0 or v>256 for v in e[0]+e[1]) for e in mat[1])
   if base in ('mud_bricks','smooth_stone','brown_stained_glass','gray_concrete','sandstone','bricks','white_stained_glass','bookshelf','smooth_sandstone','tinted_glass'):city[base]=city.get(base,0)+1
  except (Unsupported,KeyError,ValueError,TypeError) as e:
   states[id]=0;reason[str(e)[:80]]+=1
count=max(states)+1
# VFT1: u32 protocol/state count/material count/tile count; dense u16 states,
# material flags+element count, elements lo/hi and six fixed 10-byte faces,
# then original RGBA tiles.
with a.output.open('xb') as f:
 f.write(b'VFT4'+struct.pack('<4I',a.protocol,count,len(materials),len(tiles)))
 f.write(struct.pack('<'+'H'*count,*[states.get(i,0) for i in range(count)]))
 for flags,elems in materials:
  f.write(bytes([flags,len(elems)]))
  for lo,hi,faces,shade,transformed,sheet in elems:
   f.write(struct.pack("<6h",*(lo+hi))+bytes([shade,int(bool(transformed))]))
   for face in faces:f.write(struct.pack('<H4H4B',*(face or (0,0,0,0,0,0,0,0,0))))
   if transformed:
    for pts in transformed:f.write(struct.pack('<12h',*(tuple(v for q in pts for v in q) if pts else (0,)*12)))
 for t in tiles:f.write(t)
 print(json.dumps({'states':len(states),'bound':bound,'dynamic_approximation':dynamic_approx,'invisible_model':invisible_models,'air':sum(v==1 for v in states.values()),'unknown':sum(v==0 for v in states.values()),'unique_materials':len(materials),'tiles':len(tiles),'animated_first_frames':animated,'weighted_representative':weighted,'multipart':multi,'rotated_quantized':rotated,'sheet_resampled_states':sheet_states,'sheet_tiles':len(sheet_tiles),'banner_tinted_tiles':len(banner_tints),'overhanging':overhang,'city':city,'unsupported':reason},sort_keys=True))


if a.tile_map:
 with a.tile_map.open('x') as f:
  for path,(id,_) in sorted(tilemap.items(),key=lambda x:x[1][0]):
   d=read('assets/minecraft/textures/'+path+'.png')
   if struct.unpack('>II',d[16:24])!=(16,16):continue
   f.write(f'{id} assets/minecraft/textures/{path}.png\n')

if a.oracle:
 with a.oracle.open('xb') as f:
  for path,(id,_) in sorted(tilemap.items(),key=lambda x:x[1][0]):
   d=read('assets/minecraft/textures/'+path+'.png')
   if struct.unpack('>II',d[16:24])!=(16,16):continue
   f.write(struct.pack('<II',id,len(d)));f.write(d)

if a.fluid_animation:
 # Exact still-fluid source animation schedules. Flowing sprites are 32px
 # and require separate UV/model work; not silently substituted here.
 data=bytearray(b'VFA1'+struct.pack('<IB',a.protocol,2))
 for path in ('block/water_still','block/lava_still'):
  id=tilemap[path][0];n,rgba=png(read('assets/minecraft/textures/'+path+'.png'))
  meta=obj('assets/minecraft/textures/'+path+'.png.mcmeta')['animation']
  if meta.get('interpolate',False):raise Unsupported('interpolated animation')
  duration=meta.get('frametime',1);frames=meta.get('frames',list(range(n)))
  if type(duration)!=int or not 1<=duration<=1200 or not 1<=len(frames)<=128:raise Unsupported('animation timing')
  seq=[]
  for frame in frames:
   ix,dt=(frame,duration) if type(frame)==int else (frame['index'],frame.get('time',duration))
   if type(ix)!=int or type(dt)!=int or not 0<=ix<n or not 1<=dt<=1200:raise Unsupported('animation entry')
   seq.append((ix,dt))
  data+=struct.pack('<IBB',id,n,len(seq))
  for ix,dt in seq:data+=struct.pack('<BH',ix,dt)
  data+=rgba
 with a.fluid_animation.open('xb') as f:f.write(data)
