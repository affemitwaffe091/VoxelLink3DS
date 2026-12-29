#!/usr/bin/env python3
"""Project metadata and texture files from an explicitly authorized local pack.
Does not execute mods, fetch URLs, decode PNG pixels, or redistribute assets.
"""
import argparse
import hashlib
import json
import pathlib
import re
import shutil
import stat
import struct
import zipfile
import zlib

MAX_INPUT = 96 * 1024 * 1024
MAX_TOTAL = 128 * 1024 * 1024
MAX_ENTRY = 4 * 1024 * 1024
MAX_JSON = 128 * 1024
MAX_INDEX = 2 * 1024 * 1024
MAX_ENTRIES = 8192
MAX_CATALOG = 2 * 1024 * 1024
MAX_TEXTURES = 4096
MAX_MODELS = 4096
MAX_BINDINGS = 8192
MAX_STATES = 8192
BASE = re.compile(r"[a-z0-9._-]+", re.ASCII)
ARCHIVE_PART = re.compile(r"[A-Za-z0-9._+$()@ -]+", re.ASCII)

class Invalid(ValueError):
    pass

def path_parts(rel):
    if not isinstance(rel, str) or not rel or len(rel) > 512 or "\\" in rel or ":" in rel:
        raise Invalid("invalid archive path")
    parts = rel.split("/")
    if any(not p or p in (".", "..") or not ARCHIVE_PART.fullmatch(p) for p in parts):
        raise Invalid("unsafe archive path")
    return parts

def safe_id(identifier, default=None):
    if not isinstance(identifier, str):
        raise Invalid("non-string resource id")
    if ":" not in identifier and default:
        identifier = default + ":" + identifier
    ns, sep, path = identifier.partition(":")
    if not sep or len(identifier) > 192 or ns in (".", "..") or not BASE.fullmatch(ns):
        raise Invalid("invalid resource id")
    if any(not BASE.fullmatch(x) or x in (".", "..") for x in path.split("/")):
        raise Invalid("invalid resource path")
    return identifier

def slot(value):
    if not isinstance(value, str) or len(value) > 64 or not BASE.fullmatch(value):
        raise Invalid("invalid property/slot")
    return value

def state_key(value):
    if not isinstance(value, str) or len(value) > 192:
        raise Invalid("invalid blockstate key")
    if not value:
        return "-"
    pairs = {}
    for pair in value.split(","):
        k, sep, v = pair.partition("=")
        if not sep or slot(k) in pairs:
            raise Invalid("bad or repeated property")
        pairs[k] = slot(v)
    return ",".join(k + "=" + pairs[k] for k in sorted(pairs))

def no_duplicates(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise Invalid("duplicate JSON key")
        result[key] = value
    return result

def bad_constant(_):
    raise Invalid("non-finite JSON value")

def read_json(data):
    try:
        result = json.loads(data.decode("utf-8"), object_pairs_hook=no_duplicates,
                            parse_constant=bad_constant)
    except (UnicodeError, json.JSONDecodeError, RecursionError, ValueError) as e:
        raise Invalid(f"invalid JSON: {type(e).__name__}") from e
    if not isinstance(result, dict):
        raise Invalid("expected JSON object")
    return result

def check_archive(archive):
    infos = archive.infolist()
    if len(infos) > MAX_ENTRIES:
        raise Invalid("archive entry count exceeds bound")
    seen = set()
    total = 0
    for i in infos:
        name = i.filename[:-1] if i.is_dir() else i.filename
        path_parts(name)
        if i.orig_filename != i.filename:
            raise Invalid("archive name was truncated")
        normalized = name.casefold()
        if normalized in seen:
            raise Invalid("duplicate archive path (case-insensitive)")
        seen.add(normalized)
        typ = stat.S_IFMT(i.external_attr >> 16)
        if typ not in (0, stat.S_IFDIR if i.is_dir() else stat.S_IFREG):
            raise Invalid("special file or symlink in archive")
        if i.flag_bits & 1 or i.compress_type not in (zipfile.ZIP_STORED, zipfile.ZIP_DEFLATED):
            raise Invalid("unsupported/encrypted archive entry")
        if i.file_size > MAX_ENTRY or i.file_size > 200 * max(1, i.compress_size):
            raise Invalid("entry size/ratio exceeds bound")
        total += i.file_size
        if total > MAX_TOTAL:
            raise Invalid("archive size exceeds bound")
    return {i.filename:i for i in infos if not i.is_dir()}

def bounded_read(archive, info, limit):
    if info.file_size > limit:
        raise Invalid("selected resource exceeds bound")
    with archive.open(info) as f:
        data = f.read(limit + 1)
        if len(data) != info.file_size or len(data) > limit or f.read(1):
            raise Invalid("invalid selected resource length")
    return data

def png_dimensions(data):
    if len(data)<33 or data[:8]!=b"\x89PNG\r\n\x1a\n" or data[8:16]!=b"\x00\x00\x00\rIHDR":
        raise Invalid("invalid PNG header")
    if zlib.crc32(data[12:29]) != int.from_bytes(data[29:33],"big"):
        raise Invalid("invalid PNG header CRC")
    width, height = struct.unpack(">II", data[16:24])
    if not (1 <= width <= 1024 and 1 <= height <= 1024):
        raise Invalid("PNG dimensions exceed bound")
    # Check only metadata; a future bounded decoder must validate image contents.
    return width, height

def asset_id(path, directory, ext):
    parts = path.split("/",3)
    if len(parts)!=4 or parts[0]!="assets" or parts[2]!=directory or not parts[3].endswith(ext):
        return None
    return safe_id(parts[1]+":"+parts[3][:-len(ext)])

def project_cube(obj, identifier):
    if set(obj)-{"parent","textures","elements","ambientocclusion","display","gui_light"}:
        return [f"geometry {identifier} unsupported"]
    if "elements" not in obj:
        return []
    elems=obj["elements"]
    if not isinstance(elems,list) or len(elems)!=1 or not isinstance(elems[0],dict):
        return [f"geometry {identifier} unsupported"]
    el=elems[0]
    directions=("west","east","down","up","north","south")
    if (set(el)-{"from","to","faces","shade"} or el.get("from")!=[0,0,0] or
        el.get("to")!=[16,16,16] or el.get("shade",True) is not True or
        not isinstance(el.get("faces"),dict) or set(el["faces"])!=set(directions)):
        return [f"geometry {identifier} unsupported"]
    result=[f"geometry {identifier} cube"]
    for direction in directions:
        face=el["faces"][direction]
        if (not isinstance(face,dict) or set(face)-{"texture","cullface","uv","rotation"} or
            face.get("cullface")!=direction or face.get("uv",[0,0,16,16])!=[0,0,16,16] or
            face.get("rotation",0)!=0 or not isinstance(face.get("texture"),str)):
            return [f"geometry {identifier} unsupported"]
        ref=face["texture"]
        if ref.startswith("#"):
            slot(ref[1:])
        else:
            ref=safe_id(ref,"minecraft")
        result.append(f"face {identifier} {direction} {ref}")
    return result

def project_elements(obj, identifier):
    unsupported=[f"geometry {identifier} unsupported"]
    if set(obj)-{"parent","textures","elements","ambientocclusion","display","gui_light"}:
        return unsupported
    elems=obj.get("elements")
    if not isinstance(elems,list) or not 1<=len(elems)<=16:
        return unsupported
    def coords(value,n):
        return isinstance(value,list) and len(value)==n and all(type(v) is int and 0<=v<=16 for v in value)
    lines=[f"geometry {identifier} elements"]
    dirs=("west","east","down","up","north","south")
    for idx,el in enumerate(elems):
        if not isinstance(el,dict) or set(el)-{"from","to","faces","shade"} or el.get("shade",True) is not True:
            return unsupported
        lo,hi,faces=el.get("from"),el.get("to"),el.get("faces")
        if not coords(lo,3) or not coords(hi,3) or any(a>=b for a,b in zip(lo,hi)):
            return unsupported
        if not isinstance(faces,dict) or not faces or set(faces)-set(dirs):
            return unsupported
        lines.append(f"box {identifier} {idx} "+" ".join(map(str,lo+hi)))
        for d,face in sorted(faces.items()):
            if not isinstance(face,dict) or set(face)-{"texture","cullface","uv","rotation"} or face.get("rotation",0)!=0:
                return unsupported
            uv=face.get("uv")
            if not coords(uv,4) or uv[0]>=uv[2] or uv[1]>=uv[3] or not isinstance(face.get("texture"),str):
                return unsupported
            di=dirs.index(d)
            cull="cullface" in face
            if cull and (face["cullface"]!=d or (hi[di//2] if di%2 else lo[di//2])!=(16 if di%2 else 0)):
                return unsupported
            ref=face["texture"]
            if ref.startswith("#"):
                slot(ref[1:])
            else:
                ref=safe_id(ref,"minecraft")
            lines.append(f"boxface {identifier} {idx} {di} {int(cull)} "+" ".join(map(str,uv))+" "+ref)
    return lines

def import_assets(archive, infos, output):
    lines=["VLM1"]
    counts={"textures":0,"models":0,"bindings":0,"states":0,"unsupported_variants":0,"models_with_geometry":0}
    textures=[]
    for path in sorted(infos):
        if (identifier:=asset_id(path, "textures", ".png")) is not None:
            data=bounded_read(archive,infos[path],MAX_ENTRY)
            w,h=png_dimensions(data)
            counts["textures"]+=1
            if counts["textures"]>MAX_TEXTURES:
                raise Invalid("texture count exceeds bound")
            textures.append(path)
            lines.append(f"texture {identifier} {path} {w} {h}")
        elif (identifier:=asset_id(path, "models", ".json")) is not None:
            obj=read_json(bounded_read(archive,infos[path],MAX_JSON))
            parent=safe_id(obj["parent"],"minecraft") if "parent" in obj else "-"
            counts["models"]+=1
            counts["models_with_geometry"]+=int("elements" in obj)
            if counts["models"]>MAX_MODELS:
                raise Invalid("model count exceeds bound")
            lines.append(f"model {identifier} {parent}")
            binds=obj.get("textures",{})
            if not isinstance(binds,dict):
                raise Invalid("bad texture bindings")
            for key, value in sorted(binds.items()):
                slot(key)
                if isinstance(value,str) and value.startswith("#"):
                    slot(value[1:])
                else:
                    value=safe_id(value,"minecraft")
                counts["bindings"]+=1
                if counts["bindings"]>MAX_BINDINGS:
                    raise Invalid("binding count exceeds bound")
                lines.append(f"bind {identifier} {key} {value}")
            projected=project_cube(obj,identifier)
            if projected==[f"geometry {identifier} unsupported"]:
                projected=project_elements(obj,identifier)
            lines.extend(projected)
        elif (identifier:=asset_id(path,"blockstates",".json")) is not None:
            obj=read_json(bounded_read(archive,infos[path],MAX_JSON))
            if "multipart" in obj:
                counts["unsupported_variants"]+=1
                continue
            variants=obj.get("variants")
            if not isinstance(variants,dict):
                raise Invalid("bad blockstate variants")
            if "" in variants and len(variants)!=1:
                raise Invalid("mixed unconditional and conditional variants")
            canonical=set()
            for key, value in sorted(variants.items()):
                key=state_key(key)
                if key in canonical:
                    raise Invalid("duplicate canonical blockstate")
                canonical.add(key)
                if len(canonical)>MAX_STATES or counts["states"]+counts["unsupported_variants"]>=MAX_STATES:
                    raise Invalid("state count exceeds bound")
                # Weighted groups, custom fields, rotations and uvlock need a
                # renderer adapter; never silently convert to single models.
                if (not isinstance(value,dict) or set(value)-{"model","x","y","uvlock","weight"}
                    or "model" not in value or value.get("x",0)!=0 or value.get("y",0)!=0
                    or value.get("uvlock",False) is not False or value.get("weight",1)!=1):
                    counts["unsupported_variants"]+=1
                    lines.append(f"match {identifier} {key} -")
                    continue
                model=safe_id(value["model"],"minecraft")
                counts["states"]+=1
                if counts["states"]>MAX_STATES:
                    raise Invalid("state count exceeds bound")
                lines.append(f"match {identifier} {key} {model}")
    lines.append("END")
    payload=("\n".join(lines)+"\n").encode("ascii")
    if len(payload)>MAX_CATALOG or any(len(l)>640 for l in lines):
        raise Invalid("device catalog limit exceeded")
    # Caller opted in to local asset import; only listed texture files are
    # copied. Never execute JARs, extract class files, or expand the entire pack.
    for path in textures:
        target=output.joinpath(*path_parts(path))
        target.parent.mkdir(parents=True,exist_ok=True)
        with target.open("xb") as f:
            f.write(bounded_read(archive,infos[path],MAX_ENTRY))
    (output/"catalog.vlm").write_bytes(payload)
    return counts

def digest(value, digits):
    if not isinstance(value,str) or not re.fullmatch(r"[a-fA-F0-9]{"+str(digits)+r"}",value):
        raise Invalid("invalid modpack digest")
    return value.lower()

def bounded_text(value):
    if not isinstance(value,str) or not (1<=len(value)<=128) or any(ord(c)<32 or ord(c)>126 for c in value):
        raise Invalid("invalid metadata string")
    return value

def dependency_plan(archive, infos):
    info=infos.get("modrinth.index.json")
    if not info:
        return None
    doc=read_json(bounded_read(archive,info,MAX_INDEX))
    if type(doc.get("formatVersion")) is not int or doc["formatVersion"]!=1 or doc.get("game")!="minecraft":
        raise Invalid("unsupported mrpack version/game")
    dep=doc.get("dependencies")
    if not isinstance(dep,dict) or len(dep)>32 or "minecraft" not in dep:
        raise Invalid("invalid dependency table")
    dependencies={bounded_text(k):bounded_text(v) for k,v in sorted(dep.items())}
    files=doc.get("files")
    if not isinstance(files,list) or len(files)>4096:
        raise Invalid("invalid modpack file table")
    plans=[]
    seen=set()
    for entry in files:
        if not isinstance(entry,dict):
            raise Invalid("invalid modpack file")
        path=entry.get("path")
        path_parts(path)
        key=path.casefold()
        if key in seen:
            raise Invalid("duplicate modpack file")
        seen.add(key)
        hashes=entry.get("hashes")
        size=entry.get("fileSize")
        env=entry.get("env",{})
        if (not isinstance(hashes,dict) or type(size) is not int or not 0<=size<=512*1024*1024
            or not isinstance(env,dict) or set(env)-{"client","server"}):
            raise Invalid("invalid modpack file metadata")
        client=env.get("client","required")
        server=env.get("server","required")
        if client not in ("required","optional","unsupported") or server not in ("required","optional","unsupported"):
            raise Invalid("invalid modpack env")
        # No download URLs are consumed or fetched. Required files are only
        # expected dependencies, NOT proof their Java code works.
        plans.append({"path":path,"fileSize":size,"sha1":digest(hashes.get("sha1"),40),
                      "sha512":digest(hashes.get("sha512"),128),"client":client,"server":server})
    return {"dependencies":dependencies,"files":plans,"automatic_download":False,
            "native_compatibility_verified":False}

def describe_mod_archive(archive, infos):
    result=[]
    info=infos.get("fabric.mod.json")
    if info:
        obj=read_json(bounded_read(archive,info,MAX_JSON))
        if obj.get("schemaVersion")!=1:
            raise Invalid("unsupported Fabric metadata version")
        dependencies=obj.get("depends",{})
        if not isinstance(dependencies,dict) or len(dependencies)>128:
            raise Invalid("invalid Fabric dependencies")
        dep={}
        for name,value in sorted(dependencies.items()):
            if isinstance(value,str):
                dep[bounded_text(name)]=bounded_text(value)
            elif isinstance(value,list) and 0<len(value)<=16:
                dep[bounded_text(name)]=[bounded_text(x) for x in value]
            else:
                raise Invalid("unsupported Fabric dependency metadata")
        environment=obj.get("environment","*")
        if environment not in ("*","client","server"):
            raise Invalid("invalid Fabric environment")
        result.append({"loader":"fabric","mod_id":bounded_text(obj.get("id")),
                       "version":bounded_text(obj.get("version")),"environment":environment,
                       "depends":dep,"native_runtime_supported":False})
    # TOML is host metadata only, never execute embedded scripts/classes.
    for name in ("META-INF/neoforge.mods.toml","META-INF/mods.toml"):
        info=infos.get(name)
        if not info:
            continue
        try:
            import tomllib
            obj=tomllib.loads(bounded_read(archive,info,MAX_JSON).decode("utf-8"))
        except (ImportError, ValueError, UnicodeError, RecursionError) as e:
            raise Invalid("invalid/unsupported Forge-style TOML metadata") from e
        mods=obj.get("mods")
        table=obj.get("dependencies",{})
        if not isinstance(mods,list) or not 1<=len(mods)<=128 or not isinstance(table,dict):
            raise Invalid("invalid Forge-style mod metadata")
        for mod in mods:
            if not isinstance(mod,dict):
                raise Invalid("invalid Forge-style mod entry")
            mod_id=bounded_text(mod.get("modId"))
            stored=[]
            deps=table.get(mod_id,[])
            if not isinstance(deps,list) or len(deps)>128:
                raise Invalid("invalid Forge-style dependencies")
            for dep in deps:
                if not isinstance(dep,dict):
                    raise Invalid("invalid Forge-style dependency")
                stored.append({"mod_id":bounded_text(dep.get("modId")),
                               "version_range":bounded_text(dep.get("versionRange","*")),
                               "side":bounded_text(dep.get("side","BOTH")),
                               "type":bounded_text(dep.get("type","required" if dep.get("mandatory",True) else "optional"))})
            result.append({"loader":"neoforge" if name.endswith("neoforge.mods.toml") else "forge",
                           "mod_id":mod_id,"version":bounded_text(mod.get("version")),
                           "loader_range":bounded_text(obj.get("loaderVersion","*")),
                           "depends":stored,"native_runtime_supported":False})
    return result

def run(input_path,output_path):
    p=pathlib.Path(input_path)
    if not p.is_file() or p.stat().st_size>MAX_INPUT:
        raise Invalid("input missing or exceeds archive bound")
    output=pathlib.Path(output_path)
    # No overwrite; on failure remove only the fresh directory we created.
    output.mkdir(mode=0o700,parents=False,exist_ok=False)
    try:
        with zipfile.ZipFile(p) as archive:
            infos=check_archive(archive)
            plan=dependency_plan(archive,infos)
            mods=describe_mod_archive(archive,infos)
            counts=import_assets(archive,infos,output)
        if plan is not None:
            (output/"dependencies.json").write_text(json.dumps(plan,sort_keys=True,indent=2)+"\n",encoding="utf-8")
        if mods:
            (output/"mods.json").write_text(json.dumps(mods,sort_keys=True,indent=2)+"\n",encoding="utf-8")
        digestor=hashlib.sha256()
        with p.open("rb") as f:
            for chunk in iter(lambda:f.read(1024*1024),b""):
                digestor.update(chunk)
        report={"assets":counts,"dependency_plan":plan is not None,"native_compatibility_verified":False,
                "source_sha256":digestor.hexdigest()}
        (output/"report.json").write_text(json.dumps(report,sort_keys=True,indent=2)+"\n",encoding="utf-8")
        return report
    except BaseException:
        shutil.rmtree(output)
        raise

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive")
    parser.add_argument("new_output_directory")
    parser.add_argument("--authorized",action="store_true",help="assert permission to use these local assets")
    args=parser.parse_args()
    if not args.authorized:
        parser.error("local asset authorization required")
    try:
        print(json.dumps(run(args.archive,args.new_output_directory),sort_keys=True))
    except (OSError,ValueError,RuntimeError,zipfile.BadZipFile) as e:
        parser.exit(1,f"import refused: {e}\n")
if __name__=="__main__":
    main()
