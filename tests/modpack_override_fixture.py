import json,pathlib,zipfile,sys
root=pathlib.Path(sys.argv[1]);root.mkdir()
m={"formatVersion":1,"game":"minecraft","dependencies":{"minecraft":"1.21.1","fabric-loader":"0.16.0"},"files":[{"path":"mods/foo.jar","env":{"client":"optional"},"hashes":{"sha1":"a"*40,"sha512":"b"*128},"fileSize":10,"downloads":["https://cdn.modrinth.com/data/abc/versions/def/foo.jar"]}]}
def new(name):
    z=zipfile.ZipFile(root/name,'w',zipfile.ZIP_DEFLATED)
    z.writestr('modrinth.index.json',json.dumps(m));return z
with new('ok.mrpack') as z:
    z.writestr('overrides/config/test.json','{shared}')
    z.writestr('client-overrides/config/test.json','{client}')
    z.writestr('overrides/config/extra.txt','hello')
    z.writestr('overrides/mods/blocked.jar','not a java runtime')
    z.writestr('server-overrides/config/server.txt','server only')
with new('traversal.mrpack') as z:z.writestr('overrides/config/../../outside.txt','bad')
with new('link.mrpack') as z:
    info=zipfile.ZipInfo('overrides/config/a.txt');info.create_system=3;info.external_attr=0o120777 << 16;z.writestr(info,'/etc')
with new('collision.mrpack') as z:
    z.writestr('overrides/config/Foo.txt','a');z.writestr('client-overrides/config/foo.txt','b')
