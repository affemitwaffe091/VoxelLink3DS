#!/usr/bin/env python3
import os, re, subprocess, sys
from pathlib import Path
# Audit linked SVC declarations, don't grant additional capabilities automatically.
elf=Path(sys.argv[1]); rsf=Path(sys.argv[2])
s=rsf.read_text().split('SystemCallAccess:',1)[1].split('ServiceAccessControl:',1)[0]
allowed={int(n,0) for n in re.findall(r'^[ \t]+[A-Za-z0-9_]+:[ \t]*(0x[0-9A-Fa-f]+|[0-9]+)\s*$',s,re.M)}
objdump=os.path.join(os.environ.get('DEVKITARM','/opt/devkitpro/devkitARM'),'bin','arm-none-eabi-objdump')
out=subprocess.check_output([objdump,'-d',str(elf)],text=True)
actual={int(n,16) for n in re.findall(r'\bsvc\s+(0x[0-9a-fA-F]+)',out)}
assert actual, 'No SVCs found; inspect toolchain'
assert actual<=allowed,'Missing declared SVC: '+str(sorted(actual-allowed))
print('Linked ordinary service calls checked:',len(actual),'of',len(allowed),'declared; no auto-grants')
