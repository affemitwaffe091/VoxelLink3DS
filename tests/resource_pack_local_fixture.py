#!/usr/bin/env python3
"""Original generated inert test archives; no external resource bytes."""
import io,struct,hashlib,pathlib,subprocess,sys,tempfile,zipfile,warnings
def sha(p):return hashlib.sha1(p.read_bytes()).hexdigest()
with tempfile.TemporaryDirectory() as d:
    p=pathlib.Path(d)
    good=p/'good.zip'
    with zipfile.ZipFile(good,'w') as z:
        z.writestr('pack.mcmeta','{}')
        z.writestr('assets/demo/models/test.json','{"a":1}',zipfile.ZIP_DEFLATED)
        z.writestr('assets/demo/shaders/evil.txt','never expose')
    bad=[]
    for i,name in enumerate(('assets/demo/../escape','/absolute','assets/demo/../../escape','assets/demo/evil\\x.json','pack.mcmeta')):
        f=p/f'bad{i}.zip'
        with warnings.catch_warnings(),zipfile.ZipFile(f,'w') as z:
            warnings.simplefilter('ignore');z.writestr('pack.mcmeta','{}');z.writestr(name,'bad')
        bad += [str(f),sha(f)]
    broken=p/'broken.zip';broken.write_bytes(good.read_bytes()[:-1]);bad += [str(broken),sha(broken)]
    bad += [str(good),'0'*40]
    subprocess.run([sys.argv[1],str(good),sha(good),*bad],check=True)
    class Stream(io.BytesIO):
        def seekable(self):return False
        def seek(self,*args):raise io.UnsupportedOperation()
    out=Stream()
    with zipfile.ZipFile(out,'w') as z:
        z.writestr('pack.mcmeta','{}')
        z.writestr('assets/demo/models/test.json','{"a":1}',zipfile.ZIP_DEFLATED)
        z.writestr('assets/demo/shaders/evil.txt','never expose')
        z.comment=b'ordinary archive comment'
    streamed=p/'stream.zip';streamed.write_bytes(out.getvalue())
    raw=bytearray(out.getvalue());i=raw.index(b'PK\x07\x08');raw[i+8]^=1
    broken_descriptor=p/'broken-descriptor.zip';broken_descriptor.write_bytes(raw)
    subprocess.run([sys.argv[1],str(streamed),sha(streamed),str(broken_descriptor),sha(broken_descriptor),*bad],check=True)
