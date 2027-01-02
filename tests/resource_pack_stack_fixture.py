#!/usr/bin/env python3
import tempfile,pathlib,zipfile,hashlib,subprocess,sys
with tempfile.TemporaryDirectory() as d:
    p=pathlib.Path(d)/'neutral.zip'
    with zipfile.ZipFile(p,'w') as z:z.writestr('pack.mcmeta','{}')
    subprocess.run([sys.argv[1],str(p),hashlib.sha1(p.read_bytes()).hexdigest()],check=True)
