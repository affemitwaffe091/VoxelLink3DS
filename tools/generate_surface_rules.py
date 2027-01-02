#!/usr/bin/env python3
"""Generate bounded factual surface metadata from authorized local server API and reports."""
import argparse,pathlib,json,zipfile,collections
def main():
 a=argparse.ArgumentParser()
 a.add_argument("reports",type=pathlib.Path);a.add_argument("jar",type=pathlib.Path);a.add_argument("oracle",type=pathlib.Path);a.add_argument("output",type=pathlib.Path)
 p=a.parse_args();blocks=json.loads((p.reports/"blocks.json").read_text())
 names={};properties={}
 for name,row in blocks.items():
  for state in row["states"]:
   i=state["id"];assert i not in names;names[i]=name;properties[i]=state.get("properties",{})
 if sorted(names)!=list(range(37840)):raise ValueError("not exact 779 block registry")
 groups=collections.defaultdict(list)
 with zipfile.ZipFile(p.jar) as z:
  climb=json.loads(z.read("data/minecraft/tags/block/climbable.json"))["values"]
  if not all(name in blocks for name in climb):raise ValueError("unknown climbable tag")
 for name in climb:
  for state in blocks[name]["states"]:groups["cell.climbable=true;"].append(state["id"])
 for line in p.oracle.read_text().splitlines():
  if not line.startswith("SURFACE "):continue
  _,ident,name,speed,jump,fluid,height=line.split();i=int(ident)
  if names[i]!=name:raise ValueError("oracle mapping mismatch")
  f=float(speed);j=float(jump);h=float(height)
  if not 0<=f<=1 or not 0<=j<=1 or not 0<=h<=1:raise ValueError("unexpected factor")
  if f!=1:groups[f"cell.motion_factor={f}f;"].append(i)
  if j!=1:groups[f"cell.jump_factor={j}f;"].append(i)
  if fluid.endswith("lava"):
   groups[f"cell.lava_height={h}f;cell.solid=false;cell.selectable=false;cell.fluid_metadata_known=true;"].append(i)
  if name=="minecraft:cobweb":groups["cell.stuck_xz=.25f;cell.stuck_y=.05f;"].append(i)
  if name=="minecraft:sweet_berry_bush":groups["cell.stuck_xz=.8f;cell.stuck_y=.75f;"].append(i)
  if name=="minecraft:slime_block":groups["cell.bounce=true;"].append(i)
  if name=="minecraft:bubble_column":
   v=-1 if properties[i]["drag"]=="true" else 1
   groups[f"cell.bubble={v};cell.water_height={h}f;cell.solid=false;cell.selectable=false;cell.fluid_metadata_known=true;"].append(i)
 def ranges(ids):
  q=sorted(set(ids));start=end=q[0];out=[]
  for i in q[1:]:
   if i==end+1:end=i
   else:out.append((start,end));start=end=i
  out.append((start,end));return out
 text="// Generated local official 26.4.1 registry and SurfaceReport.java metadata.\n// Exact protocol 779 only. Context-dependent shape/equipment interactions are not synthesized.\n"
 for stmt,ids in sorted(groups.items()):
  condition="||".join(f"(state>={a}&&state<={b})" if a!=b else f"state=={a}" for a,b in ranges(ids))
  text+=f"if({condition}){{{stmt}}}\n"
 p.output.write_text(text)
if __name__=="__main__":main()
