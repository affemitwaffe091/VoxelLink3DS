#!/usr/bin/env python3
"""Verify base resource compass frame equivalence without exporting assets."""
import hashlib,json,sys,zipfile
source=sys.argv[1]
# Matching authorized known local client source only.
with open(source,'rb') as f:assert hashlib.file_digest(f,'sha1').hexdigest()=='c51ee711a01fe08367403248f57ab6be85b372ac'
with zipfile.ZipFile(source) as jar: root=json.loads(jar.read('assets/minecraft/items/compass.json'))['model']
assert root['property']=='minecraft:has_component' and root['component']=='minecraft:lodestone_tracker'
a,b=dict(root['on_true']),dict(root['on_false'])
assert a.pop('target')=='lodestone' and b.pop('target')=='spawn' and a==b
assert a['type']=='minecraft:range_dispatch' and a['property']=='minecraft:compass' and a['scale']==32.0 and len(a['entries'])==33
print('Exact local base lodestone/spawn compass frame model definitions identical aside target: 33 entries PASS')
