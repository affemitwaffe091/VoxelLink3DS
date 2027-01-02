#!/usr/bin/env python3
import hashlib,json,pathlib,subprocess,sys,zipfile
root=pathlib.Path(sys.argv[2]);root.mkdir(parents=True,exist_ok=True)
jar=root/'modrinth-Project-Version.jar'
with zipfile.ZipFile(jar,'w',zipfile.ZIP_DEFLATED) as z:
    z.writestr('fabric.mod.json',json.dumps({'schemaVersion':1,'id':'fixture','version':'1.0','name':'Neutral fixture','depends':{'minecraft':'26.4.1'}}))
    z.writestr('assets/fixture/marker.txt','original neutral fixture')
raw=jar.read_bytes()
subprocess.run([sys.argv[1],str(root),hashlib.sha1(raw).hexdigest(),hashlib.sha512(raw).hexdigest(),str(len(raw))],check=True)
