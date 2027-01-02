#!/usr/bin/env python3
"""Independent Python cryptography oracle for the 779 transport helper, no sockets or accounts."""
import hashlib,hmac,base64,struct,subprocess,sys
from cryptography.hazmat.primitives.asymmetric.x25519 import X25519PrivateKey,X25519PublicKey
from cryptography.hazmat.primitives.serialization import Encoding,PublicFormat
from cryptography.hazmat.primitives.ciphers import Cipher,algorithms,modes
from cryptography.hazmat.primitives.kdf.hkdf import HKDF
from cryptography.hazmat.primitives.hashes import SHA256

def derive(secret,salt,label,length):
    return HKDF(algorithm=SHA256(),length=length,salt=salt,info=label.encode()).derive(secret)
def ivs(tag):
    hashcode=1
    for v in tag: hashcode=(hashcode*31+(v if v<128 else v-256))&0xffffffff
    if hashcode>=2**31:hashcode-=2**32
    state=(hashcode^0x5deece66d)&(2**48-1)
    result=bytearray()
    for _ in range(8):
        state=(state*0x5deece66d+11)&(2**48-1)
        result+=struct.pack('<I',state>>16)
    return bytes(result)
def main():
    key=X25519PrivateKey.from_private_bytes(bytes(range(32)))
    server=key.public_key().public_bytes(Encoding.DER,PublicFormat.SubjectPublicKeyInfo)
    protocol=int(sys.argv[2]) if len(sys.argv)>2 else 779
    p=subprocess.Popen([sys.argv[1],server.hex(),str(protocol)],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True)
    try:
        lines=[p.stdout.readline().strip() for _ in range(4)]
        public,tag,digest,ciphertext=bytes.fromhex(lines[0]),bytes.fromhex(lines[1]),lines[2],bytes.fromhex(lines[3])
        shared=key.exchange(X25519PublicKey.from_public_bytes(public[12:]))
        rawsalt=struct.pack('>Q',0xab0123456789cdef)
        salt=rawsalt+struct.pack('>QQQ',3195254534265565831,8302438179253405948,6794457759077931664)
        idtext='a=fixture;b=VoxelFixture';conn=idtext+';protocol='+str(protocol)
        send=derive(shared,salt,'b_to_a;'+conn,16);recv=derive(shared,salt,'a_to_b;'+conn,16)
        vk=derive(shared,salt,'verify;'+idtext,32);ak=derive(shared,salt,'authenticate;'+idtext,32)
        transcript=b'+'.join((struct.pack('>I',protocol),rawsalt,b'\x02',b'fixture',server,b'VoxelFixture',public))
        assert tag==hmac.new(vk,transcript,hashlib.sha256).digest()
        expected=hmac.new(ak,server+b'+'+public,hashlib.sha256).digest()[:25]
        assert digest==base64.b32hexencode(expected).decode('ascii')
        init=ivs(tag)
        decoder=Cipher(algorithms.AES(send),modes.CFB8(init[16:])).decryptor()
        assert decoder.update(ciphertext)+decoder.finalize()==b'abcdefghi'
        encoder=Cipher(algorithms.AES(recv),modes.CFB8(init[:16])).encryptor()
        response=encoder.update(b'return-packet')+encoder.finalize()
        p.stdin.write(response.hex()+'\n');p.stdin.flush()
        assert p.stdout.readline().strip()=='decryption segmentation PASS'
        assert p.wait(timeout=5)==0
        print('779 X25519/HKDF/verify/digest/CFB8, bidirectional segmented stream: independent oracle PASS')
    finally:
        if p.poll() is None:p.kill();p.wait()
if __name__=='__main__':main()
