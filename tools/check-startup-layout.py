#!/usr/bin/env python3
"""Check independent ordinary application ELF/cxi layout, not console acceptance."""
import struct,sys,pathlib
elf=pathlib.Path(sys.argv[1]).read_bytes();cxi=pathlib.Path(sys.argv[2]).read_bytes()
assert elf[:6]==b'\x7fELF\x01\x01' and cxi[0x100:0x104]==b'NCCH'
_,_,_,_,entry,phoff,_,_,_,phentsize,phnum,*_=struct.unpack_from('<16sHHIIIIIHHHHHH',elf)
assert entry==0x100000 and phentsize==32
segments=[struct.unpack_from('<8I',elf,phoff+i*phentsize) for i in range(phnum)]
loads=[p for p in segments if p[0]==1];assert len(loads)==3
assert [p[6] for p in loads]==[5,4,6], 'expected RX/R/RW segments'
ex=cxi[0x200:0x600];u32=lambda at:struct.unpack_from('<I',ex,at)[0]
assert u32(0x1c)==0x40000
for i,p in enumerate(loads):
 _,offset,vaddr,paddr,filesz,memsz,flags,align=p
 at=(0x10,0x20,0x30)[i]
 assert u32(at)==vaddr==paddr and offset%0x1000==0 and vaddr%0x1000==0
 assert filesz<=memsz and offset+filesz<=len(elf)
 assert u32(at+4)*4096>=filesz and u32(at+8)==filesz
 if i:assert loads[i-1][2]+loads[i-1][5]<=vaddr
 assert u32(0x3c)==memsz-filesz if i==2 else True
 print(f'LOAD {i}: addr={vaddr:08x}, file={filesz}, memory={memsz}, flags={flags}')
deps={x for x in struct.unpack_from('<48Q',ex,0x40) if x}
expected={0x0004013000000000|n for n in (0x2402,0x1702,0x1c02,0x1d02,0x3302,0x2e02,0x2f02)}
assert deps==expected
assert ex[0x20c:0x20f]==bytes([3,1,4])
assert 0x18<=ex[0x20f]<=0x3f, f"Out-of-range ordinary userland main priority: {ex[0x20f]:#x}"
assert ex[0x20f]==0x30, "Expected documented default ordinary main priority"
print('ELF entry/segments, exheader addresses/sizes and ordinary dependency/CPU declarations PASS; no physical startup inferred')
