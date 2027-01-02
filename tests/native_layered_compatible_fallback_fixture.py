#!/usr/bin/env python3
"""Local generated resource roots only; preserve originals via read-only links."""
import os,pathlib,shutil,sys,subprocess
exe,old11,old12,current,out=map(pathlib.Path,sys.argv[1:]);out.mkdir(exist_ok=False)
def regular_tree(src,dst):
 if not src.is_dir() or any(p.is_symlink() for p in src.rglob('*')):raise ValueError(src)
 shutil.copytree(src,dst,copy_function=os.link)
def fixture(prior,generation,label):
 root=out/label;root.mkdir();parent=root/'layers';parent.mkdir()
 regular_tree(current/'native-assets-779-v17',root/'native-assets-779-v17')
 regular_tree(prior/('native-assets-779-v'+str(generation)),root/('native-assets-779-v'+str(generation)))
 source=prior/'layer-fixture'
 for name in ('low.zip','high.zip','bad.zip'): os.link(source/name,parent/name)
 candidates=[p for p in source.iterdir() if p.is_dir() and p.name.startswith('pack-') and len(p.name)==69]
 if len(candidates)!=1: raise ValueError(candidates)
 regular_tree(candidates[0],parent/candidates[0].name)
 return root,parent
compatible,parent=fixture(old12,12,'compatible');partial,partial_parent=fixture(old11,11,'partial')
subprocess.check_call([str(exe),str(compatible),str(parent),str(partial),str(partial_parent)])
