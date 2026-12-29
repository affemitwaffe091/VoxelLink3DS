#!/usr/bin/env python3
"""Build a version-tagged compact collision cache only from explicit local metadata inputs.

No automatic network fetch. Source/redistribution rights and protocol-version matching remain
the caller's responsibility. The generator emits provenance hashes and approximation counts.
"""
import argparse
import hashlib
import json
import math
from pathlib import Path
import struct
import sys

UNIT = 4096
MAX_STATES = 262144
MAX_GROUPS = 16383
MAX_BOXES = 65536
MAX_JSON = 16 * 1024 * 1024
UNKNOWN = 0xFFFF
SELECTABLE = 0x4000
APPROXIMATE = 0x8000
EMPTY = ()
CUBE = ((0, 0, 0, UNIT, UNIT, UNIT),)

def integer(value, label):
    if type(value) is not int:
        raise ValueError(f"{label} must be an integer")
    return value

def unique_object(items):
    result={}
    for key,value in items:
        if key in result:
            raise ValueError(f"duplicate JSON key {key}")
        result[key]=value
    return result

def read_json(path):
    if path.stat().st_size > MAX_JSON:
        raise ValueError(f"{path.name} JSON exceeds limit")
    raw = path.read_bytes()
    return json.loads(raw,object_pairs_hook=unique_object), hashlib.sha256(raw).hexdigest()

def quantize(shape):
    # Unsupported geometry receives a conservative cube approximation instead of truncation.
    if not isinstance(shape, list) or len(shape) > 8:
        return CUBE, False
    result = []
    for box in shape:
        if not isinstance(box, list) or len(box) != 6:
            return CUBE, False
        if any(type(x) not in (int, float) or not math.isfinite(x) or abs(x) > 2 for x in box):
            return CUBE, False
        scaled = [float(x) * UNIT for x in box]
        coords = tuple(round(v) for v in scaled)
        if any(abs(q-v)>1e-7 for q,v in zip(coords, scaled)):
            return CUBE, False
        if not (0 <= coords[0] < coords[3] <= UNIT and
                0 <= coords[1] < coords[4] <= 2*UNIT and
                0 <= coords[2] < coords[5] <= UNIT):
            return CUBE, False
        result.append(coords)
    return tuple(sorted(set(result))), True

def generate(blocks, geometry):
    if not isinstance(blocks,list) or not isinstance(geometry,dict):
        raise ValueError("unexpected source format")
    names = geometry.get("blocks")
    shapes = geometry.get("shapes")
    if not isinstance(names,dict) or not isinstance(shapes,dict):
        raise ValueError("unexpected shape maps")
    entries=[]
    max_state=-1
    for b in blocks:
        if not isinstance(b,dict) or not isinstance(b.get("name"),str):
            raise ValueError("invalid block metadata")
        start=integer(b.get("minStateId"),"minStateId")
        end=integer(b.get("maxStateId"),"maxStateId")
        if not (0 <= start <= end < MAX_STATES):
            raise ValueError("state bounds exceeded")
        entries.append((start,end,b["name"]))
        max_state=max(max_state,end)
    if max_state<0:
        raise ValueError("no block states")
    states=[UNKNOWN]*(max_state+1)
    seen=[False]*(max_state+1)
    groups=[EMPTY,CUBE]
    ids={EMPTY:0,CUBE:1}
    unknown_count=approx_count=exact_count=0
    non_target={"air","cave_air","void_air","water","lava"}
    for start,end,name in sorted(entries):
        n=end-start+1
        if name not in names:
            mapping=[None]*n
        else:
            raw=names[name]
            if type(raw) is int:
                mapping=[raw]*n
            elif isinstance(raw,list) and len(raw)==n and all(type(v) is int for v in raw):
                mapping=raw
            else:
                raise ValueError(f"state/shape cardinality mismatch for {name}")
        for offset,shape_id in enumerate(mapping):
            state=start+offset
            if seen[state]:
                raise ValueError("overlapping state IDs")
            seen[state]=True
            if shape_id is None or str(shape_id) not in shapes:
                unknown_count+=1
                continue
            boxes,exact=quantize(shapes[str(shape_id)])
            if boxes not in ids:
                if len(groups)>=MAX_GROUPS:
                    raise ValueError("shape group capacity exceeded")
                ids[boxes]=len(groups);groups.append(boxes)
            entry=ids[boxes]
            if name.split(":")[-1] not in non_target:entry|=SELECTABLE
            if not exact:
                approx_count+=1;entry|=APPROXIMATE
            else:
                exact_count+=1
            states[state]=entry
    unknown_count+=sum(not x for x in seen)
    flattened=[b for group in groups for b in group]
    if len(flattened)>MAX_BOXES:
        raise ValueError("box capacity exceeded")
    return states,groups,flattened,{"exact_states":exact_count,"approximate_states":approx_count,
          "unknown_states":unknown_count,"groups":len(groups),"boxes":len(flattened),"states":len(states)}

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--blocks",type=Path,required=True)
    parser.add_argument("--shapes",type=Path,required=True)
    parser.add_argument("--protocol",type=int,required=True)
    parser.add_argument("--version",required=True)
    parser.add_argument("--source-note",required=True,help="Reviewed provenance/license/metadata revision")
    parser.add_argument("--output",type=Path,required=True)
    args=parser.parse_args()
    if not 0<args.protocol<=0xffffffff or not args.version or not args.source_note:
        raise ValueError("explicit correct version/protocol and source note required")
    blocks,block_hash=read_json(args.blocks)
    geometry,shape_hash=read_json(args.shapes)
    states,groups,boxes,stats=generate(blocks,geometry)
    out=bytearray(struct.pack("<4sIIIII",b"VLC1",args.protocol,len(states),len(groups),len(boxes),0))
    for entry in states:out+=struct.pack("<H",entry)
    start=0
    for group in groups:
        out+=struct.pack("<IHH",start,len(group),0)
        start+=len(group)
    for box in boxes:out+=struct.pack("<6H",*box)
    args.output.write_bytes(out)
    receipt={"version":args.version,"protocol":args.protocol,"source":args.source_note,
      "block_sha256":block_hash,"shape_sha256":shape_hash,"output_sha256":hashlib.sha256(out).hexdigest(),
      "bytes":len(out),**stats}
    args.output.with_suffix(args.output.suffix+".json").write_text(json.dumps(receipt,indent=2,sort_keys=True)+"\n")
    print(json.dumps(receipt,sort_keys=True))

if __name__=="__main__":
    try:main()
    except (OSError,ValueError,TypeError,KeyError,OverflowError) as error:
        print(f"collision table refused: {error}",file=sys.stderr)
        sys.exit(1)
