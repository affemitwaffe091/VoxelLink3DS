#!/usr/bin/env python3
from pathlib import Path
import struct, sys, hashlib
p=Path(sys.argv[1]); b=p.read_bytes()
assert len(b)>0x2020
hdr,typ,ver,cert,ticket,tmd,meta,content=struct.unpack_from('<IHHIIIIQ',b)
assert hdr==0x2020 and typ==0 and ver==0 and cert and ticket and tmd and content
align=lambda n:(n+63)&~63
at=align(hdr)+align(cert)+align(ticket)
assert at+tmd<=len(b)
# TMD signature body offset is fixed by the declared signature algorithm.
sig=int.from_bytes(b[at:at+4],'big'); offsets={0x10000:0x240,0x10001:0x140,0x10002:0x80,0x10003:0x240,0x10004:0x140,0x10005:0x80}
body=at+offsets[sig]
assert int.from_bytes(b[body+0x4c:body+0x54],'big')==0x000400000a3e7d00
assert int.from_bytes(b[body+0x9c:body+0x9e],'big')==(int(sys.argv[2]) if len(sys.argv)>2 else 5129)
assert int.from_bytes(b[body+0x9e:body+0xa0],'big')==1
ct=at+align(tmd)
assert ct+content<=len(b)
record=body+0x9c4
assert record+48==at+tmd
assert int.from_bytes(b[record:record+4],'big')==2
assert int.from_bytes(b[record+8:record+16],'big')==content
assert hashlib.sha256(b[ct:ct+content]).digest()==b[record+16:record+48], 'TMD content digest mismatch'
assert b[ct+0x100:ct+0x104]==b'NCCH'
assert int.from_bytes(b[ct+0x118:ct+0x120],'little')==0x000400000a3e7d00
assert int.from_bytes(b[ct+0x400:ct+0x408],'little')==0x000400000a3e7d00
exheader_size=int.from_bytes(b[ct+0x180:ct+0x184],'little')
assert exheader_size==1024
import re
revision=int(re.search(r'application_revision=(\d+)',(Path(__file__).parent.parent/'include/app_version.hpp').read_text()).group(1))
assert int.from_bytes(b[ct+0x20e:ct+0x210],'little')==revision, 'Remaster revision differs from compiled application revision'
assert hashlib.sha256(b[ct+0x200:ct+0x200+exheader_size]).digest()==b[ct+0x160:ct+0x180]
assert b[ct+0x40d]&15==2, 'Expected 178MiB N3DS memory mode (makerom exheader flag)'
assert b[ct+0x40c]&3==3, 'Expected 804MHz and L2 declarations'
assert b[ct+0x40f]==0x30, 'Expected ordinary main thread priority 0x30'
# Kernel descriptors begin 0x370 into exheader; assert ordinary Core2 flag only,
# separately from actual physical scheduling success.
caps=struct.unpack_from('<28I',b,ct+0x570)
other=[v for v in caps if v & 0xff800000 == 0xff000000]
assert len(other)==1 and other[0]&0x2000, 'Expected normal app Core2 declaration'
# v34 restores the stock libctru DSP window used by Ani3DS.
if int.from_bytes(b[body+0x9c:body+0x9e],'big')>=2050:
    addr=0xff81ff00
    assert any(pair==(addr,0xff81ff80) for pair in zip(caps,caps[1:])), 'Missing writable NDSP data window'
    assert any(b[i:i+8]==b'dsp::DSP' for i in range(ct+0x458,ct+0x568,8)), 'Missing dsp::DSP service'
    dependencies=struct.unpack_from('<48Q',b,ct+0x240)
    assert 0x0004013000001a02 in dependencies, 'Missing DSP sysmodule dependency'
    print('Stock DSP memory, service and module dependency verified')
print('Declared 804MHz, L2, ordinary Core2; physical state unverified')
print('CIA identity/version, TMD payload digest, exheader digest and 178MiB mode verified; provisional title 000400000a3e7d00; no installation verified')
print(f'NCCH payload SHA-256 {hashlib.sha256(b[ct:ct+content]).hexdigest()}')
print(f'{p}: {len(b)} bytes SHA-256 {hashlib.sha256(b).hexdigest()}')
