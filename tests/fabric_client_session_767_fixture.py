#!/usr/bin/env python3
"""Independent neutral encrypted TCP test of Fabric 1.21.1 actual binary format.
Uses authorized reference facts to manufacture a deliberately reordered fixture;
never logs into the actual Minecraft service or claims a genuine Fabric server.
"""
import json,socket,struct,subprocess,sys,threading,hashlib,time,select
from collections import defaultdict
from io import BytesIO
from mc_fixture_779 import vi,st,frame,read_packet,read_var,named_int,send_frag
from cryptography.hazmat.primitives.asymmetric import padding,rsa
from cryptography.hazmat.primitives.serialization import Encoding,PublicFormat
from cryptography.hazmat.primitives.ciphers import Cipher,algorithms,modes
def raw_map(report,registry,old,new):
    rows={r['name']:r['raw'] for r in report['registries'][registry]}
    rows[old],rows[new]=rows[new],rows[old]
    return rows
def sync_payload(tables):
    out=bytearray(vi(1)+st('')+vi(len(tables)))
    for registry,rows in tables.items():
        out+=st(registry.split(':',1)[1]);groups=defaultdict(list)
        for name,raw in rows.items():
            n,p=name.split(':',1);groups[n].append((raw,p))
        out+=vi(len(groups));last=0
        # mod first makes negative delta across namespace groups certain.
        for namespace,members in sorted(groups.items(),reverse=True):
            members.sort();bulks=[]
            for row in members:
                if not bulks or row[0]!=bulks[-1][-1][0]+1:bulks.append([])
                bulks[-1].append(row)
            out+=st('' if namespace=='minecraft' else namespace)+vi(len(bulks))
            for bulk in bulks:
                out+=vi((bulk[0][0]-last)&0xffffffff)+vi(len(bulk))
                for raw,path in bulk:out+=st(path);last=raw
    return bytes(out)
def run(s,report,result):
 with s.accept()[0] as raw:
    raw.settimeout(8);pid,body=read_packet(raw);assert pid==0 and read_var(BytesIO(body).read)==767
    name='NeutralOwner';assert read_packet(raw)==(0,st(name)+b'\0'*15+b'\1')
    key=rsa.generate_private_key(public_exponent=65537,key_size=1024)
    pub=key.public_key().public_bytes(Encoding.DER,PublicFormat.SubjectPublicKeyInfo)
    nonce=b'\1\2\3\4';send_frag(raw,frame(1,st('fixture')+vi(len(pub))+pub+vi(4)+nonce+b'\1'))
    assert not select.select([raw],[],[],.08)[0]
    pid,b=read_packet(raw);assert pid==1;r=BytesIO(b)
    secret=key.decrypt(r.read(read_var(r.read)),padding.PKCS1v15());assert len(secret)==16
    assert key.decrypt(r.read(read_var(r.read)),padding.PKCS1v15())==nonce and not r.read()
    result.append(format(int.from_bytes(hashlib.sha1(b'fixture'+secret+pub).digest(),'big',signed=True),'x'))
    enc=Cipher(algorithms.AES(secret),modes.CFB8(secret)).encryptor();dec=Cipher(algorithms.AES(secret),modes.CFB8(secret)).decryptor()
    class Secure:
        def recv(self,n):return dec.update(raw.recv(n))
        def sendall(self,b):raw.sendall(enc.update(b))
    c=Secure();threshold=32
    c.sendall(frame(3,vi(threshold))+frame(2,b'\0'*15+b'\1'+st(name)+b'\0\1',threshold))
    assert read_packet(c,threshold)==(3,b'')
    assert read_packet(c,threshold)[0]==0
    assert read_packet(c,threshold)==(2,st('minecraft:brand')+st('VoxelLink3DS'))
    assert not select.select([raw],[],[],.08)[0]
    blocks=raw_map(report,'minecraft:block','voxel_fixture:signal_panel','minecraft:stone')
    items=raw_map(report,'minecraft:item','voxel_fixture:signal_token','minecraft:oak_planks')
    tables={'minecraft:block':blocks,'minecraft:item':items}
    tags=vi(2)
    for registry,mapping in tables.items():
        entries=report['tags'][registry];tags+=st(registry)+vi(len(entries))
        for tag,names in entries.items():tags+=st(tag)+vi(len(names))+b''.join(vi(mapping[n]) for n in names)
    # This intentionally sends real tag contents before registry sync; native
    # must defer decoding until exact new server->native map commits.
    c.sendall(frame(13,tags,threshold)+frame(1,st('minecraft:register')+b'fabric:registry/sync/complete',threshold))
    assert read_packet(c,threshold)==(2,st('minecraft:register')+b'fabric:registry/sync/direct')
    sync=sync_payload(tables)
    for i in range(0,len(sync),701):c.sendall(frame(1,st('fabric:registry/sync/direct')+sync[i:i+701],threshold))
    assert not select.select([raw],[],[],.08)[0], 'ack before complete fragment'
    c.sendall(frame(1,st('fabric:registry/sync/direct'),threshold))
    assert read_packet(c,threshold)==(2,st('fabric:registry/sync/complete'))
    registry=st('minecraft:dimension_type')+vi(1)+st('minecraft:overworld')+b'\1\x0a'+named_int('min_y',-16)+named_int('height',32)+b'\0'
    c.sendall(frame(7,registry,threshold)+frame(3,b'',threshold))
    assert read_packet(c,threshold)==(3,b'')
    join=struct.pack('>i',123)+b'\0'+vi(1)+st('minecraft:overworld')+vi(1)+vi(4)+vi(4)+b'\0\1\0'+vi(0)+st('minecraft:overworld')+struct.pack('>Q',0)+bytes([0,255,0,0,0])+vi(0)+b'\1'
    # Actual after raw block order swap: air one state, panel six states,
    # panel state index3 has wire raw4; index1 is raw2.
    assert blocks['minecraft:air']==0 and blocks['voxel_fixture:signal_panel']==1 and items['voxel_fixture:signal_token']==36
    first=struct.pack('>H',0)+b'\0'+vi(0)+vi(0)+b'\0'+vi(1)+vi(0)
    second=struct.pack('>H',4096)+b'\0'+vi(4)+vi(0)+b'\0'+vi(1)+vi(0)
    sections=first+second;chunk=struct.pack('>ii',-2,3)+b'\x0a\0'+vi(len(sections))+sections+b'\0'*7
    tele=struct.pack('>dddffB',-30.5,1.,48.5,90.,0.,0)+vi(42)
    slots=b''.join((vi(3)+vi(36)+b'\0\0' if i==36 else b'\0') for i in range(46))
    c.sendall(frame(43,join,threshold)+frame(39,chunk,threshold)+frame(64,tele,threshold)+frame(19,bytes([0,1,46])+slots+b'\0',threshold))
    assert read_packet(c,threshold)[0]==7 # actual neutral certificate
    assert read_packet(c,threshold)==(18,st('minecraft:register')+b'voxel_fixture:neutral_notice')
    assert read_packet(c,threshold)==(0,vi(42))
    c.sendall(frame(25,st('minecraft:register')+b'voxel_fixture:neutral_notice',threshold)+frame(25,st('voxel_fixture:neutral_notice')+b'\x09',threshold))
    assert read_packet(c,threshold)==(18,st('voxel_fixture:neutral_notice')+b'\x0a')
    assert read_packet(c,threshold)==(14,bytes([0,1,0,36,0,0,1,0,36,0,3,36,0,0]))
    pos=(((-31)&0x3ffffff)<<38)|((48&0x3ffffff)<<12)
    c.sendall(frame(21,bytes([0,2,0,36,0]),threshold)+frame(21,bytes([255,2,255,255,3,36,0,0]),threshold)+frame(9,struct.pack('>Q',pos)+vi(2),threshold))
    time.sleep(.15)
    print("Independent actual-reference Fabric registry fragments, raw tag deferral, exact ACK, play channel, remapped chunk/item/block update validated")
if __name__=='__main__':
 assert len(sys.argv)==4
 report=json.load(open(sys.argv[2]));result=[];errors=[]
 with socket.socket() as s:
    s.bind(('127.0.0.1',0));s.listen(1)
    def worker():
        try:run(s,report,result)
        except Exception as e:errors.append(e)
    t=threading.Thread(target=worker,daemon=True);t.start()
    p=subprocess.run([sys.argv[1],str(s.getsockname()[1]),sys.argv[3]],capture_output=True,text=True,timeout=20)
    t.join(timeout=10)
    print(p.stdout);print(p.stderr)
    assert not errors,errors
    assert p.returncode==0 and result and 'NEUTRAL_DIGEST '+result[0] in p.stdout
