#!/usr/bin/env python3
"""Project locally authorized vanilla banner sheets + exact server pattern IDs.
Output private VBP1 data, not redistributable assets. No network access.
"""
import argparse,json,os,pathlib,re,struct,zipfile
from owner_png_rgba import png
DYES=("white","orange","magenta","light_blue","yellow","lime","pink","gray","light_gray","cyan","purple","blue","brown","green","red","black")
PREFIX="data/minecraft/banner_pattern/"
def read(z,n,cap=1<<20):
 i=z.getinfo(n)
 if i.file_size>cap:raise ValueError("entry bound")
 return z.read(i)
def crop(data,back=False):
 w,h,p=png(data,True)
 if (w,h)!=(64,64):raise ValueError("unexpected vanilla banner dimensions")
 # Exactly the cloth UV region used in static VFT4: source [1,21) x [1,41).
 return bytes(p[(sy*w+sx)*4+c] for y in range(16) for x in range(16)
  for sy,sx in [(1+(2*y+1)*40//32,(22 if back else 1)+(2*x+1)*20//32)] for c in range(4))
def name(s):
 b=s.encode("ascii")
 if not 0<len(b)<=128:raise ValueError("ID bound")
 return bytes([len(b)])+b
def write_private(path,data):
 with os.fdopen(os.open(path,os.O_WRONLY|os.O_CREAT|os.O_EXCL,0o600),"wb") as f:f.write(data)
def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument("client",type=pathlib.Path);p.add_argument("server",type=pathlib.Path);p.add_argument("output",type=pathlib.Path)
 p.add_argument("--protocol",type=int,required=True);p.add_argument("--authorized",action="store_true",required=True);p.add_argument("--oracle",type=pathlib.Path)
 p.add_argument("--both-sides",action="store_true")
 a=p.parse_args()
 if a.protocol!=779 or a.client.stat().st_size>64<<20 or a.server.stat().st_size>128<<20:raise ValueError("unreviewed inputs")
 with zipfile.ZipFile(a.client) as client,zipfile.ZipFile(a.server) as server:
  if len(set(client.namelist()))!=len(client.namelist()) or len(set(server.namelist()))!=len(server.namelist()):raise ValueError("duplicate archives")
  colors={}
  for dye in DYES:
   w,h,rgba=png(read(client,"assets/minecraft/textures/block/"+dye+"_wool.png"),True)
   if (w,h)!=(16,16):raise ValueError("wool dimensions")
   colors[dye]=bytes(sum(rgba[c::4])//256 for c in range(3))
  base_sheet=read(client,"assets/minecraft/textures/entity/banner/banner_base.png");base=crop(base_sheet)+(crop(base_sheet,True) if a.both_sides else b"")
  if any(a!=255 for a in base[3::4]):raise ValueError("base not opaque")
  patterns={}
  for n in server.namelist():
   if not n.startswith(PREFIX) or not n.endswith(".json"):continue
   key=n[len(PREFIX):-5];asset=json.loads(read(server,n,4096)).get("asset_id")
   if not re.fullmatch(r"[a-z0-9_]+",key) or not isinstance(asset,str) or not re.fullmatch(r"minecraft:[a-z0-9_]+",asset):raise ValueError("unreviewed pattern mapping")
   sheet=read(client,"assets/minecraft/textures/entity/banner/"+asset[10:]+".png")
   patterns["minecraft:"+key]=crop(sheet)+(crop(sheet,True) if a.both_sides else b"")
  if not 0<len(patterns)<=64:raise ValueError("pattern count")
  blob=(b"VBP2" if a.both_sides else b"VBP1")+struct.pack("<IH",a.protocol,len(patterns))+b"".join(name(d)+colors[d] for d in DYES)+base+b"".join(name(k)+v for k,v in sorted(patterns.items()))
  write_private(a.output,blob)
  if a.oracle:
   # Independent reference per-pixel, same documented integer approximation.
   out=bytearray()
   for i in range(0,len(base),4):
    rgb=[round(base[i+c]*colors["red"][c]/255) for c in range(3)]
    for pattern,dye in (("minecraft:stripe_top","white"),("minecraft:border","black")):
     mask=patterns[pattern];alpha=mask[i+3]/255
     rgb=[round(round(mask[i+c]*colors[dye][c]/255)*alpha+rgb[c]*(1-alpha)) for c in range(3)]
    out.extend(rgb+[255])
   write_private(a.oracle,out)
  print(json.dumps({"patterns":len(patterns),"dyes":len(colors),"tile_bytes":len(base),"catalog_bytes":len(blob),"partial_alpha_samples":sum(0<v<255 for mask in patterns.values() for v in mask[3::4])},sort_keys=True))
if __name__=="__main__":main()
