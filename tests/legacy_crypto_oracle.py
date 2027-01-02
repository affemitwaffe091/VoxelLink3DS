#!/usr/bin/env python3
"""Independent legacy Java cryptographic transport oracle; no accounts or server."""
import hashlib,subprocess,sys
from cryptography.hazmat.primitives.asymmetric import padding,rsa
from cryptography.hazmat.primitives.serialization import Encoding,PublicFormat
from cryptography.hazmat.primitives.ciphers import Cipher,algorithms,modes
key=rsa.generate_private_key(public_exponent=65537,key_size=1024)
public=key.public_key().public_bytes(Encoding.DER,PublicFormat.SubjectPublicKeyInfo)
with subprocess.Popen([sys.argv[1],public.hex()],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True) as p:
    encrypted_secret,challenge,digest,ciphertext=[p.stdout.readline().strip() for _ in range(4)]
    secret=key.decrypt(bytes.fromhex(encrypted_secret),padding.PKCS1v15())
    assert len(secret)==16 and key.decrypt(bytes.fromhex(challenge),padding.PKCS1v15())==bytes([1,2,3,4])
    proof=hashlib.sha1(b"fixture"+secret+public).digest()
    assert digest==format(int.from_bytes(proof,"big",signed=True),"x")
    decryption=Cipher(algorithms.AES(secret),modes.CFB8(secret)).decryptor()
    assert decryption.update(bytes.fromhex(ciphertext))==b"abcdefghi"
    encryption=Cipher(algorithms.AES(secret),modes.CFB8(secret)).encryptor()
    p.stdin.write(encryption.update(b"return-packet").hex()+"\n");p.stdin.flush()
    assert p.stdout.readline().strip()=="legacy segmentation PASS" and p.wait(timeout=5)==0
print("Legacy Java RSA/PKCS1v15, signed SHA1 session proof and bidirectional AES/CFB8 independent oracle PASS")
