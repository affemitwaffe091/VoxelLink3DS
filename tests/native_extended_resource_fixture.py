#!/usr/bin/env python3
"""Original neutral metadata + PNGs only; no protected game assets or audio."""
import zipfile,json,struct,zlib,pathlib,sys
r=pathlib.Path(sys.argv[1]);r.mkdir(parents=True,exist_ok=True)
def chunk(t,b):return struct.pack('>I',len(b))+t+b+struct.pack('>I',zlib.crc32(t+b))
def png(w,h,pixel):
 return b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',w,h,8,6,0,0,0))+chunk(b'IDAT',zlib.compress(b''.join(b'\0'+b''.join(bytes(pixel(x,y)) for x in range(w)) for y in range(h))))+chunk(b'IEND',b'')
for sub in ('font','gui','sound'): (r/sub).mkdir(exist_ok=True)
with zipfile.ZipFile(r/'font'/'overlay.zip','w') as z:
 z.writestr('pack.mcmeta',json.dumps({'pack':{'pack_format':104,'description':'neutral test'}}));z.writestr('assets/minecraft/font/default.json',json.dumps({'providers':[{'type':'bitmap','file':'minecraft:font/neutral.png','height':8,'ascent':7,'chars':['A']}]}));z.writestr('assets/minecraft/textures/font/neutral.png',png(8,8,lambda x,y:(255,255,255,255 if x==0 and y==0 else 0)))
with zipfile.ZipFile(r/'gui'/'overlay.zip','w') as z:
 z.writestr('pack.mcmeta',json.dumps({'pack':{'pack_format':104,'description':'neutral test'}}));z.writestr('assets/minecraft/textures/gui/sprites/hud/heart/full.png',png(9,9,lambda x,y:(23,201,37,255)))
with zipfile.ZipFile(r/'sound'/'low.zip','w') as z:
 z.writestr('pack.mcmeta','{}');z.writestr('assets/minecraft/sounds/mob/allay/custom.ogg',b'neutral metadata-only fixture');z.writestr('assets/minecraft/sounds.json',json.dumps({'entity.allay.hurt':{'replace':True,'sounds':['mob/allay/custom']},'block.stone.step':{'replace':True,'sounds':['step/stone']},'music.game':{'replace':True,'sounds':['music/song']}}));z.writestr('assets/minecraft/sounds/step/stone.ogg',b'fixture')
with zipfile.ZipFile(r/'sound'/'high.zip','w') as z:
 z.writestr('pack.mcmeta','{}');z.writestr('assets/minecraft/sounds.json',json.dumps({'block.stone.step':{'replace':True,'sounds':['step/stone','step/stone2']},'block.wood.step':{'replace':False,'sounds':['step/wood']}}))
with zipfile.ZipFile(r/'sound'/'bad.zip','w') as z:
 z.writestr('pack.mcmeta','{}');z.writestr('assets/minecraft/sounds.json','{"truncated":')
(r/'particle').mkdir(exist_ok=True)
with zipfile.ZipFile(r/'particle'/'overlay.zip','w') as z:
 z.writestr('pack.mcmeta','{}');z.writestr('assets/minecraft/textures/particle/angry.png',png(8,8,lambda x,y:(17,191,51,255)));z.writestr('assets/minecraft/particles/block.json',json.dumps({'textures':['minecraft:angry']}))

(r/'map').mkdir(exist_ok=True)
with zipfile.ZipFile(r/'map'/'overlay.zip','w') as z:
 z.writestr('pack.mcmeta','{}');z.writestr('assets/minecraft/textures/map/decorations/black_banner.png',png(16,16,lambda x,y:(19,180,51,255)))
(r/'item-style').mkdir(exist_ok=True)
with zipfile.ZipFile(r/'item-style'/'overlay.zip','w') as z:
 z.writestr('pack.mcmeta','{}');z.writestr('assets/minecraft/textures/item/leather_helmet.png',png(16,16,lambda x,y:(33,177,72,255)));z.writestr('assets/minecraft/textures/palettes/trim/quartz.png',png(8,1,lambda x,y:(20+x*15,51,201,255)));z.writestr('assets/minecraft/atlases/items.json',json.dumps({'sources':[]}))
