"""Private synthetic local-only VoxelLink companion transport. No game/account connector."""
import hashlib,hmac,os,socket,struct
CAP=65536
# frame: direction is implicit and authenticated; sequence starts at one.
HEADER=struct.Struct(">BII")
TYPES={1:8,2:8204,3:12,4:20,5:4,6:8,7:36,8:0,9:12,10:1024}
def exact(s,n):
    if n<0 or n>CAP:raise ValueError("length")
    b=bytearray()
    while len(b)<n:
        v=s.recv(n-len(b))
        if not v:raise EOFError()
        b.extend(v)
    return bytes(b)
def tag(k,*parts):
    return hmac.digest(k,b"".join(parts),"sha256")
def pair(s,key,server):
    if s.family!=socket.AF_UNIX or len(key)!=32:raise ValueError("local only")
    s.settimeout(2)
    if server:
        n=os.urandom(32);s.sendall(n)
        c=exact(s,32);proof=exact(s,32)
        if not hmac.compare_digest(proof,tag(key,b"VLC1-client",n,c)):raise ValueError("pair")
        s.sendall(tag(key,b"VLC1-server",n,c))
    else:
        n=exact(s,32);c=os.urandom(32);s.sendall(c+tag(key,b"VLC1-client",n,c))
        if not hmac.compare_digest(exact(s,32),tag(key,b"VLC1-server",n,c)):raise ValueError("pair")
    return Link(s,tag(key,b"VLC1-s2c",n,c) if server else tag(key,b"VLC1-c2s",n,c),
                tag(key,b"VLC1-c2s",n,c) if server else tag(key,b"VLC1-s2c",n,c),server)
def validate(t,p,server_send):
    if t not in TYPES or len(p)!=TYPES[t] or ((t==6)==server_send):raise ValueError("schema/direction")
    if t==1:
        generation,flags=struct.unpack(">II",p)
        if not generation or flags:raise ValueError("world")
    if t in (2,3):
        x,y,z=struct.unpack_from(">iii",p)
        if not(-128<=x<=128 and -16<=y<=31 and -128<=z<=128):raise ValueError("section")
    if t==4:
        entity,x,y,z,kind=struct.unpack(">IiiiI",p)
        if not entity or entity>4096 or kind>31 or max(abs(x),abs(y),abs(z))>1000000:raise ValueError("entity")
    if t==5:
        slot,item,count=struct.unpack(">BHB",p)
        if slot>=46 or count>64 or bool(item)!=bool(count):raise ValueError("slot")
    if t==6:
        tick,buttons,reserved=struct.unpack(">IHH",p)
        if not tick or buttons&~31 or reserved:raise ValueError("input")
    if t==7:
        size,=struct.unpack_from(">I",p)
        if size!=1024:raise ValueError("neutral RGBA16 descriptor")
    if t==9:
        generation,tick,flags=struct.unpack(">III",p)
        if not generation or not tick or flags:raise ValueError("checkpoint")
class Link:
    def __init__(self,s,tx,rx,server):self.s=s;self.tx=tx;self.rx=rx;self.server=server;self.out=0;self.inc=0;self.resource_digest=None
    def send(self,t,p):
        validate(t,p,self.server)
        if self.out>=0xffffffff:raise ValueError("sequence exhausted")
        seq=self.out+1;h=HEADER.pack(t,seq,len(p))
        self.s.sendall(h+p+tag(self.tx,h,p));self.out=seq
    def recv(self):
        h=exact(self.s,HEADER.size);t,seq,n=HEADER.unpack(h)
        if self.inc>=0xffffffff or seq!=self.inc+1 or t not in TYPES or n!=TYPES[t]:raise ValueError("frame")
        p=exact(self.s,n)
        if not hmac.compare_digest(exact(self.s,32),tag(self.rx,h,p)):raise ValueError("MAC")
        validate(t,p,not self.server)
        if t==1 or t==8:self.resource_digest=None
        if t==7:self.resource_digest=p[4:]
        if t==10:
            if self.resource_digest is None or not hmac.compare_digest(self.resource_digest,hashlib.sha256(p).digest()):raise ValueError("resource digest")
            self.resource_digest=None
        self.inc=seq;return t,p
def exercise(consumer=None):
    import threading,time,subprocess
    key=os.urandom(32);a,b=socket.socketpair();errors=[]
    section=struct.pack(">iii",0,0,0)+struct.pack(">4096H",*[i%31 for i in range(4096)])
    def provider():
        try:
            l=pair(a,key,True)
            l.send(1,struct.pack(">II",1,0));l.send(2,section)
            l.send(4,struct.pack(">IiiiI",1,100,200,300,2));l.send(5,struct.pack(">BHB",0,1,3))
            tile=bytes([40,90,160,255])*256
            l.send(7,struct.pack(">I",len(tile))+hashlib.sha256(tile).digest());l.send(10,tile)
            assert l.recv()==(6,struct.pack(">IHH",1,1,0))
            l.send(9,struct.pack(">III",1,1,0));l.send(3,section[:12]);l.send(8,b"")
        except Exception as e:errors.append(str(e))
        finally:a.close()
    t=threading.Thread(target=provider);now=time.monotonic();t.start()
    frames=[]
    def receive():
        t,p=l.recv();frames.append(bytes([t])+struct.pack(">H",len(p))+p);return t
    try:
        l=pair(b,key,False)
        assert [receive() for _ in range(6)]==[1,2,4,5,7,10]
        l.send(6,struct.pack(">IHH",1,1,0))
        assert [receive() for _ in range(3)]==[9,3,8]
        try: l.recv();raise AssertionError("unexpected frame")
        except EOFError:pass
    finally:b.close();t.join(3)
    assert not errors and not t.is_alive(),errors
    if consumer:
        result=subprocess.run([consumer],input=b"".join(frames),capture_output=True,timeout=3,check=True)
        assert result.stdout==b"section=1 value=3\ninventory=3\nresource=1024\ntick=1\nnative consumer closed\n",result.stdout
        print(result.stdout.decode().strip())
    print("synthetic authenticated local socketpair fixture PASS, total ms",round((time.monotonic()-now)*1000,3))
if __name__=="__main__":
    import sys
    exercise(sys.argv[1] if len(sys.argv)==2 else None)
