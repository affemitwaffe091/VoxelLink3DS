#!/usr/bin/env python3
"""Original neutral model for the independently authored Fabric signal_orb fixture.
No external assets, pixels, music, or code. Writes only the chosen output root.
"""
import argparse,json,pathlib,struct,zlib
p=argparse.ArgumentParser();p.add_argument('root',type=pathlib.Path);a=p.parse_args();root=a.root/'assets'/'voxel_fixture'
def write(name,value):
 f=root/name;f.parent.mkdir(parents=True,exist_ok=True);f.write_text(json.dumps(value,separators=(',',':'),sort_keys=True)+'\n')
geometry={'format_version':'1.12.0','minecraft:geometry':[{'description':{'identifier':'geometry.voxel_fixture.signal_orb','texture_width':64,'texture_height':64},'bones':[
 {'name':'root','pivot':[0,8,0],'cubes':[{'origin':[-4,4,-4],'size':[8,8,8],'uv':[0,0]}],'locators':{'socket':[0,12,0]}},
 {'name':'left_fin','parent':'root','pivot':[-4,8,0],'cubes':[{'origin':[-6,5,-3],'size':[2,6,6],'uv':[32,0]}]},
 {'name':'right_fin','parent':'root','pivot':[4,8,0],'cubes':[{'origin':[4,5,-3],'size':[2,6,6],'uv':[48,0]}]},
 {'name':'core_light','parent':'root','pivot':[0,5,0],'cubes':[{'origin':[-2,1,-2],'size':[4,4,4],'uv':[0,20]}]}
]}]}
animations={'format_version':'1.8.0','animations':{
 'animation.voxel_fixture.signal_orb.idle':{'loop':True,'animation_length':2,'bones':{'root':{'position':{'0.0':[0,0,0],'1.0':[0,1.5,0],'2.0':[0,0,0]}},'left_fin':{'rotation':{'0.0':[0,0,-12],'1.0':[0,0,-38],'2.0':[0,0,-12]}},'right_fin':{'rotation':{'0.0':[0,0,12],'1.0':[0,0,38],'2.0':[0,0,12]}},'core_light':{'rotation':{'0.0':[0,0,0],'2.0':[0,360,0]}}}},
 'animation.voxel_fixture.signal_orb.pulse':{'loop':'hold_on_last_frame','animation_length':0.4,'bones':{'root':{'scale':{'0.0':[1,1,1],'0.15':[1.18,1.18,1.18],'0.4':[1,1,1]}},'left_fin':{'rotation':{'0.0':[0,0,0],'0.15':[0,0,-55],'0.4':[0,0,0]}},'right_fin':{'rotation':{'0.0':[0,0,0],'0.15':[0,0,55],'0.4':[0,0,0]}}}}
}}
write('geo/signal_orb.geo.json',geometry);write('animations/signal_orb.animation.json',animations)
# Independently composed teal ceramic body and amber fins, with square inset
# accents. No external texture sampling. Every UV rectangle is opaque.
rgba=bytearray(64*64*4)
for y in range(64):
 for x in range(64):
  if x<32 and y<16:
   color=(30,98,122,255) if (x+y)%4 else (44,136,156,255)
   if x%8 in (2,3,4,5) and y%8 in (2,3,4,5):color=(104,218,216,255)
   if x%8 in (0,7) or y%8 in (0,7):color=(19,49,65,255)
  elif 32<=x<64 and y<12:
   color=(215,120,31,255) if ((x//2+y//2)&1)==0 else (255,187,68,255)
   if x%8==0 or y in (0,11):color=(110,60,24,255)
  elif x<16 and 20<=y<28:
   color=(250,235,130,255) if x%4 in (1,2) and y%4 in (1,2) else (103,185,173,255)
  else:color=(0,0,0,0)
  k=(y*64+x)*4;rgba[k:k+4]=bytes(color)
def chunk(kind,data):return struct.pack('>I',len(data))+kind+data+struct.pack('>I',zlib.crc32(kind+data)&0xffffffff)
raw=b''.join(b'\0'+rgba[y*256:(y+1)*256] for y in range(64))
png=b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',64,64,8,6,0,0,0))+chunk(b'IDAT',zlib.compress(raw,9))+chunk(b'IEND',b'')
path=root/'textures'/'entity'/'signal_orb.png';path.parent.mkdir(parents=True,exist_ok=True);path.write_bytes(png)
