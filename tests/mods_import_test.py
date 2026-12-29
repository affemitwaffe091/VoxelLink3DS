#!/usr/bin/env python3
"""Generated neutral pack / modpack fixtures. No third-party assets."""
import importlib.util
import pathlib
import tempfile
import zipfile
import json
import struct
import zlib
import stat
import hashlib
import subprocess
import sys
import warnings

ROOT=pathlib.Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location("project_assets",ROOT/"tools/import_mod_assets.py")
imp=importlib.util.module_from_spec(spec)
spec.loader.exec_module(imp)

def png_chunk(tag,data):
    return struct.pack(">I",len(data))+tag+data+struct.pack(">I",zlib.crc32(tag+data))

def tiny_png():
    return b"\x89PNG\r\n\x1a\n"+png_chunk(b"IHDR",struct.pack(">IIBBBBB",1,1,8,2,0,0,0))+png_chunk(
        b"IDAT",zlib.compress(bytes([0,44,55,66])))+png_chunk(b"IEND",b"")

def make_zip(path, entries):
    with zipfile.ZipFile(path,"w",compression=zipfile.ZIP_DEFLATED) as z:
        for name,value in entries:
            if isinstance(value,dict):
                value=json.dumps(value)
            z.writestr(name,value)

def rejected(base, name, entries):
    archive=base/(name+".zip")
    out=base/(name+"-out")
    make_zip(archive,entries)
    try:
        imp.run(archive,out)
    except imp.Invalid:
        assert not out.exists(), "partial output left"
        return
    raise AssertionError("accepted malformed archive: "+name)

def main():
    binary=sys.argv[1] if len(sys.argv)>1 else str(ROOT/"build/mods_test")
    with tempfile.TemporaryDirectory() as tmp:
        base=pathlib.Path(tmp)
        archive=base/"fixture.zip"
        raw=b"local neutral dependency"
        index={"formatVersion":1,"game":"minecraft","dependencies":{"minecraft":"26.4.1","fabric-loader":"1.0-fixture"},
               "files":[{"path":"mods/demo.jar","fileSize":len(raw),"downloads":["https://example.invalid/never-fetched"],
                         "hashes":{"sha1":hashlib.sha1(raw).hexdigest(),"sha512":hashlib.sha512(raw).hexdigest()},
                         "env":{"client":"required","server":"optional"}}]}
        entries=[
            ("assets/demo/textures/block/test.png",tiny_png()),
            ("assets/demo/models/block/parent.json",{"textures":{"all":"#side","side":"demo:block/test"}}),
            ("assets/demo/models/block/child.json",{"parent":"demo:block/parent"}),
            ("assets/demo/blockstates/lamp.json",{"variants":{"lit=true,facing=north":{"model":"demo:block/child"},
                "lit=true,facing=south":{"model":"demo:block/child","y":180}}}),
            ("assets/demo/blockstates/weighted.json",{"variants":{"":[{"model":"demo:block/child"}]}}),
            ("assets/demo/blockstates/multipart.json",{"multipart":[]}),
            ("modrinth.index.json",index),
            ("fabric.mod.json",{"schemaVersion":1,"id":"demo","version":"1.0","environment":"*","depends":{"minecraft":"26.4.1"}}),
            ("META-INF/neoforge.mods.toml",'modLoader="javafml"\nloaderVersion="[1,)"\n[[mods]]\nmodId="demo2"\nversion="1.0"\n[[dependencies.demo2]]\nmodId="minecraft"\nversionRange="[26.1,)"\ntype="required"\nside="BOTH"\n'),
            ("demo/Executable.class",b"never execute")
        ]
        make_zip(archive,entries)
        out=base/"out"
        receipt=imp.run(archive,out)
        assert receipt["assets"]=={"textures":1,"models":2,"bindings":2,"states":1,
                                  "unsupported_variants":3,"models_with_geometry":0}
        assert not (out/"demo").exists()
        assert (out/"assets/demo/textures/block/test.png").read_bytes()==tiny_png()
        dep=json.loads((out/"dependencies.json").read_text())
        assert dep["dependencies"]["minecraft"]=="26.4.1"
        assert dep["files"][0]["sha512"]==hashlib.sha512(raw).hexdigest()
        assert not dep["automatic_download"] and not dep["native_compatibility_verified"]
        mods=json.loads((out/"mods.json").read_text())
        assert len(mods)==2 and all(not x["native_runtime_supported"] for x in mods)
        subprocess.run([binary,str(out/"catalog.vlm")],check=True)
        try:
            imp.run(archive,out)
        except FileExistsError:
            pass
        else:
            raise AssertionError("overwrote output")
        rejected(base,"traversal",[("../escape.png",b"x")])
        rejected(base,"backslash",[("assets\\foo\\x.png",b"x")])
        rejected(base,"absolute",[("/assets/foo",b"x")])
        with warnings.catch_warnings():
            warnings.simplefilter("ignore")
            rejected(base,"duplicate",[("foo.txt",b"x"),("foo.txt",b"y")])
        rejected(base,"case_collision",[("Foo.txt",b"x"),("foo.txt",b"y")])
        link=zipfile.ZipInfo("assets/demo/link")
        link.create_system=3
        link.external_attr=(stat.S_IFLNK|0o777)<<16
        rejected(base,"symlink",[(link,b"/etc/passwd")])
        rejected(base,"bomb",[("data.bin",b"0"*1000000)])
        rejected(base,"bad_png",[("assets/demo/textures/block/t.png",b"PNG")])
        rejected(base,"bad_id",[("assets/demo/models/item/Test.json",{})])
        rejected(base,"bad_json",[("assets/demo/models/item/t.json",'{"textures":{},"textures":{}}')])
        rejected(base,"dep_bad_path",[("modrinth.index.json",dict(index,files=[dict(index["files"][0],path="../mod.jar")]))])
        rejected(base,"dep_bad_hash",[("modrinth.index.json",dict(index,files=[dict(index["files"][0],hashes={"sha1":"bad"})]))])
        rejected(base,"bad_state",[("assets/demo/blockstates/a.json",{"variants":{"":{},"a=b":{}}})])
        print("pack/metadata roundtrip, refusals and cleanup PASS")
if __name__=="__main__":
    main()
