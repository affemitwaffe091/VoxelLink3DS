#!/usr/bin/env python3
"""Factual item-use and block interaction capability metadata from local official server.
Conservative override presence only, never predicts a successful action.
"""
import argparse,json,pathlib
def ranges(ids):
 ids=sorted(set(ids));start=end=ids[0];out=[]
 for i in ids[1:]:
  if i==end+1:end=i
  else:out.append((start,end));start=end=i
 out.append((start,end));return out
def conditions(ids,name):
 return "||".join(f"({name}>={a}&&{name}<={b})" if a!=b else f"{name}=={a}" for a,b in ranges(ids))
def main():
 a=argparse.ArgumentParser();a.add_argument("reports",type=pathlib.Path);a.add_argument("oracle",type=pathlib.Path);a.add_argument("output",type=pathlib.Path)
 p=a.parse_args();blocks=json.loads((p.reports/"blocks.json").read_text());items=json.loads((p.reports/"registries.json").read_text())["minecraft:item"]["entries"]
 if sorted(v["protocol_id"] for v in items.values())!=list(range(1686)):raise ValueError("Unexpected registry")
 interactive=set();held=set();use_on=set()
 for line in p.oracle.read_text().splitlines():
  if line.startswith("INTERACTIVE "):
   _,name=line.split();interactive.add(name)
  elif line.startswith(("HELD_USE ","USE_ON ")):
   kind,i,name=line.split();i=int(i)
   if items[name]["protocol_id"]!=i:raise ValueError("Item oracle mismatch")
   (held if kind=="HELD_USE" else use_on).add(i)
 if len(interactive)!=338 or len(held)!=24 or len(use_on)!=1313:raise ValueError("Incomplete oracle")
 for key,v in items.items():
  ns,path=key.split(":",1);file=p.reports/ns/"components/item"/(path+".json")
  if not file.exists():continue
  data=json.loads(file.read_text())["components"]
  if any(k in data for k in ("minecraft:consumable","minecraft:blocks_attacks","minecraft:instrument","minecraft:kinetic_weapon")):held.add(v["protocol_id"])
 states={s["id"] for name in interactive for s in blocks[name]["states"]}
 p.output.mkdir(parents=True,exist_ok=True)
 (p.output/"vanilla_item_interaction.inc").write_text("// Generated factual local official 779 item class override + default components.\nreturn (("+conditions(held,"id")+")?1:0) | (("+conditions(use_on,"id")+")?2:0);\n")
 (p.output/"vanilla_block_interaction.inc").write_text("// Generated factual local official 779 block method override presence.\nreturn ("+conditions(states,"state")+")?1:0;\n")
 print(len(states),len(held),len(use_on))
if __name__=="__main__":main()
