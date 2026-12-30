#!/usr/bin/env python3
"""Project authorized matching local server biome JSON + owner colormaps.
Do not publish generated proprietary color tables. No network/execution of JAR.
"""
import argparse, hashlib, json, math, pathlib, re, struct, subprocess, zipfile
MAX_CLIMATE=512
def f32(n):
    if type(n) not in (int,float) or not math.isfinite(n): raise ValueError("invalid climate")
    return struct.unpack(">f",struct.pack(">f",n))[0]
def decode_map(archive,name):
    entry="assets/minecraft/textures/colormap/"+name+".png"
    info=archive.getinfo(entry)
    if info.file_size>1024*1024: raise ValueError("PNG cap")
    png=archive.read(info)
    if len(png)<33 or png[:8]!=b"\x89PNG\r\n\x1a\n" or png[12:16]!=b"IHDR" or struct.unpack(">II",png[16:24])!=(256,256):
        raise ValueError("unexpected colormap")
    out=subprocess.run(["ffmpeg","-v","error","-f","image2pipe","-vcodec","png","-i","pipe:0","-frames:v","1","-pix_fmt","rgb24","-f","rawvideo","pipe:1"],
                       input=png,capture_output=True,check=True,timeout=10).stdout
    if len(out)!=256*256*3: raise ValueError("exact RGB colormap required")
    return out
def explicit(value):
    if value is None:return None
    if isinstance(value,str) and re.fullmatch(r"#[0-9a-fA-F]{6}",value):return value[1:].lower()
    if type(value) is int and 0<=value<=0xffffff:return f"{value:06x}"
    return "-"
def climate_color(temperature,downfall,table):
    t=min(1.,max(0.,f32(temperature)));h=min(1.,max(0.,f32(downfall)))*t
    x=int((1.-t)*255);y=int((1.-h)*255)
    offset=(y*256+x)*3
    return table[offset:offset+3].hex()
def biome_colors(data,maps):
    effects=data.get("effects",{})
    if not isinstance(effects,dict):raise ValueError("invalid effects")
    values=[]
    for field,mapkey in (("grass_color","grass"),("water_color",None),("foliage_color","foliage"),("dry_foliage_color","dry_foliage")):
        val=explicit(effects.get(field))
        if field=="grass_color" and effects.get("grass_color_modifier","none")!="none":
            val="-" # positional modifiers not modeled
        if val is None and mapkey:
            if "temperature" in data and "downfall" in data:val=climate_color(data["temperature"],data["downfall"],maps[mapkey])
        values.append(val or "-")
    attrs=data.get("attributes",{})
    for key in ("sky_color","fog_color","water_fog_color"):
        val=explicit(attrs.get("minecraft:visual/"+key)) if isinstance(attrs,dict) else None
        values.append(val or "-")
    return values
def run(owner,server,output,protocol):
    if output.exists():raise FileExistsError("will not overwrite")
    with zipfile.ZipFile(owner) as assets,zipfile.ZipFile(server) as data:
        maps={k:decode_map(assets,k) for k in ("grass","foliage","dry_foliage")}
        prefix="data/minecraft/worldgen/biome/"
        rows=[]
        names=[n for n in data.namelist() if n.startswith(prefix) and n.endswith(".json")]
        if not names or len(names)>MAX_CLIMATE or len(set(names))!=len(names):raise ValueError("biome count")
        for name in sorted(names):
            short=name[len(prefix):-5]
            if not re.fullmatch(r"[a-z0-9_]+",short):raise ValueError("unexpected biome resource")
            info=data.getinfo(name)
            if info.file_size>256*1024:raise ValueError("biome data cap")
            raw=json.loads(data.read(info))
            rows.append(("minecraft:"+short,biome_colors(raw,maps)))
        text=f"VBT2 {protocol}\n"+"".join(name+" "+" ".join(c)+"\n" for name,c in rows)+"END\n"
    with output.open("x",encoding="ascii",newline="\n") as f:f.write(text)
    return {"rows":len(rows),"known":[sum(c[i]!="-" for _,c in rows) for i in range(7)],"output_sha256":hashlib.sha256(text.encode("ascii")).hexdigest()}
if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--authorized",action="store_true",required=True)
    p.add_argument("--assets",type=pathlib.Path,required=True)
    p.add_argument("--server",type=pathlib.Path,required=True)
    p.add_argument("--output",type=pathlib.Path,required=True)
    p.add_argument("--protocol",type=int,required=True)
    a=p.parse_args()
    if a.protocol<=0:raise ValueError("protocol")
    print(json.dumps(run(a.assets,a.server,a.output,a.protocol),sort_keys=True))
