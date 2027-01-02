import json, tempfile, zipfile, subprocess, sys
from pathlib import Path
with tempfile.TemporaryDirectory() as d:
    root=Path(d)
    def package(name, entry, value):
        with zipfile.ZipFile(root/name,'w',compression=zipfile.ZIP_DEFLATED) as z:
            z.writestr(entry, value if isinstance(value,str) else json.dumps(value))
    package('fabric.jar','fabric.mod.json',{'id':'example','name':'Example Fabric','version':'1.0','depends':{'minecraft':'>=26.4'}})
    package('neo.jar','META-INF/neoforge.mods.toml','modLoader="javafml"')
    package('pack.mrpack','modrinth.index.json',{'formatVersion':1,'game':'minecraft','name':'Test','versionId':'1','dependencies':{'minecraft':'26.4.1','fabric-loader':'0.18'},'files':[{},{}]})
    package('curse.zip','manifest.json',{'manifestType':'minecraftModpack','manifestVersion':1,'name':'Example','minecraft':{'version':'26.4.1','modLoaders':[{'id':'forge-1','primary':True}]},'files':[{}]})
    package('resource.zip','pack.mcmeta',{'pack':{'description':'Test','min_format':[104,0],'max_format':[104,1]}})
    package('bad.jar','fabric.mod.json','{"id":"a","id":"b"}')
    package('deep.mrpack','modrinth.index.json','{"deep":'+'['*25+'0'+']'*25+'}')
    subprocess.check_call([sys.argv[1],str(root)])
