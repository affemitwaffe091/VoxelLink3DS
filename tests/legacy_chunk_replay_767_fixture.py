#!/usr/bin/env python3
"""Replay privately obtained real official 767 chunk codec payloads over
neutral encrypted loopback. Paths supplied explicitly; no distributed assets."""
import json,socket,struct,subprocess,sys,threading,hashlib,time,select
from collections import defaultdict
from io import BytesIO
from mc_fixture_779 import vi,st,frame,read_packet,read_var,named_int,send_frag
from cryptography.hazmat.primitives.asymmetric import padding,rsa
from cryptography.hazmat.primitives.serialization import Encoding,PublicFormat
from cryptography.hazmat.primitives.ciphers import Cipher,algorithms,modes
def run(s,paths,result):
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
    registry=st('minecraft:dimension_type')+vi(1)+st('minecraft:overworld')+b'\1\x0a'+named_int('min_y',-64)+named_int('height',384)+b'\0'
    c.sendall(frame(7,registry,threshold)+frame(3,b'',threshold))
    assert read_packet(c,threshold)==(3,b'')
    join=struct.pack('>i',123)+b'\0'+vi(1)+st('minecraft:overworld')+vi(1)+vi(4)+vi(4)+b'\0\1\0'+vi(0)+st('minecraft:overworld')+struct.pack('>Q',0)+bytes([0,255,0,0,0])+vi(0)+b'\1'
    c.sendall(frame(43,join,threshold))
    for path in paths:
        c.sendall(frame(39,open(path,'rb').read(),threshold))
    time.sleep(2)
if __name__=='__main__':
 assert 3<=len(sys.argv)<=102
 errors=[];result=[]
 with socket.socket() as s:
    s.bind(('127.0.0.1',0));s.listen(1)
    def worker():
        try:run(s,sys.argv[2:],result)
        except Exception as e:errors.append(e)
    t=threading.Thread(target=worker,daemon=True);t.start()
    p=subprocess.run([sys.argv[1],str(s.getsockname()[1]),str(len(sys.argv)-2)],capture_output=True,text=True,timeout=30)
    t.join(timeout=3)
    print(p.stdout);print(p.stderr)
    assert not errors,errors
    assert p.returncode==0
