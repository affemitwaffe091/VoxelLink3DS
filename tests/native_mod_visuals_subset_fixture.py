#!/usr/bin/env python3
"""Neutral derivative of our own original fixture, no proprietary assets.
Thousands of unrelated invalid PNG/model members must not be loaded.
"""
import hashlib,pathlib,sys,zipfile
source=pathlib.Path(sys.argv[1]);out=pathlib.Path(sys.argv[2]);assert not out.exists()
with zipfile.ZipFile(source) as src,zipfile.ZipFile(out,'w',zipfile.ZIP_DEFLATED) as z:
 for name in src.namelist():z.writestr(name,src.read(name))
 for i in range(2500):z.writestr(f'assets/unused_fixture/textures/unused/{i:04d}.png',b'not a PNG; irrelevant member must stay unopened')
 for i in range(500):z.writestr(f'assets/unused_fixture/models/unused/{i:04d}.json',b'{ intentionally malformed unrelated JSON')
b=out.read_bytes();print(len(b),hashlib.sha1(b).hexdigest(),hashlib.sha512(b).hexdigest())
