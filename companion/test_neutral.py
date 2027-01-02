"""Neutral local negative tests. No external socket or account."""
import os,socket,threading,struct
from neutral import pair,Link,HEADER,validate,exercise
exercise()
# Malformed schema/direction and bounded rejection.
for t,p,d in [(2,b"",True),(6,struct.pack(">IHH",1,32,0),False),(6,struct.pack(">IHH",1,1,0),True),(5,b"\xff\0\1\1",True)]:
    try:validate(t,p,d);raise AssertionError()
    except ValueError:pass
# Wrong secret rejects the one-session challenge.
a,b=socket.socketpair();rejected=[]
def server():
    try:pair(a,b"a"*32,True)
    except ValueError:rejected.append(True)
    finally:a.close()
t=threading.Thread(target=server);t.start()
try:
    try:pair(b,b"b"*32,False);raise AssertionError()
    except EOFError:pass
finally:b.close();t.join(3)
assert rejected==[True]
# Mutated tag and wrong sequence fail before payload acceptance.
for seq in (1,2):
    a,b=socket.socketpair()
    try:
        rx=Link(a,b"a"*32,b"b"*32,False)
        p=struct.pack(">II",1,0)
        b.sendall(HEADER.pack(1,seq,len(p))+p+b"\0"*32)
        try:rx.recv();raise AssertionError()
        except ValueError:pass
        assert rx.inc==0
    finally:a.close();b.close()
print("pair mismatch, forged frame, sequence, invalid schema PASS")
# Correct frame MAC, wrong announced neutral tile digest: fail before forwarding.
import hashlib
a,b=socket.socketpair()
try:
    tx=Link(a,b"a"*32,b"b"*32,True)
    rx=Link(b,b"b"*32,b"a"*32,False)
    tx.send(7,struct.pack(">I",1024)+hashlib.sha256(bytes(1024)).digest())
    assert rx.recv()[0]==7
    tx.send(10,b"x"*1024)
    try:rx.recv();raise AssertionError()
    except ValueError as e:assert str(e)=="resource digest"
    assert rx.inc==1
finally:a.close();b.close()
print("authenticated wrong resource digest rejected")
