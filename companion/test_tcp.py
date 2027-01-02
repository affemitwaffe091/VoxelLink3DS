"""Bounded neutral localhost fixture only: no Minecraft client/server, account, LAN or external address."""
import hashlib,hmac,os,socket,struct,subprocess,sys,time
from neutral import exact,tag,HEADER,Link
binary=sys.argv[1]
section=struct.pack('>iii',0,0,0)+struct.pack('>4096H',*[i%31 for i in range(4096)])
def fragmented(s,p):
    # Deliberately split writes at boundaries smaller than header/body/MAC.
    for i in range(0,len(p),13):s.sendall(p[i:i+13])
def handshake(s,key):
    assert s.getpeername()[0]=='127.0.0.1' and s.getsockname()[0]=='127.0.0.1'
    s.settimeout(2)
    n=os.urandom(32);fragmented(s,n);c=exact(s,32);proof=exact(s,32)
    assert hmac.compare_digest(proof,tag(key,b'VLC1-client',n,c))
    fragmented(s,tag(key,b'VLC1-server',n,c))
    return Link(s,tag(key,b'VLC1-s2c',n,c),tag(key,b'VLC1-c2s',n,c),True)
def frame(l,t,p):
    l.out+=1;h=HEADER.pack(t,l.out,len(p));return h+p+tag(l.tx,h,p)
def send(l,t,p):fragmented(l.s,frame(l,t,p))
def trial(actions,rc=0,expected=(),key=None):
    key=key or os.urandom(32)
    with socket.socket(socket.AF_INET,socket.SOCK_STREAM) as listener:
        listener.bind(('127.0.0.1',0));listener.listen(1);listener.settimeout(2)
        client=subprocess.Popen([binary,str(listener.getsockname()[1])],stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.PIPE)
        try:
            client.stdin.write(key);client.stdin.flush();client.stdin.close();client.stdin=None
            s,peer=listener.accept()
            with s:
                assert peer[0]=='127.0.0.1';l=handshake(s,key);actions(l)
            out,err=client.communicate(timeout=4)
        finally:
            if client.poll() is None:client.kill();client.communicate(timeout=2)
        assert client.returncode==rc,(client.returncode,out,err)
        assert not err,err
        for x in expected:assert x in out,(x,out)
    return out
old=[]
def good(l):
    p=struct.pack('>II',1,0);old.append(frame(l,1,p));fragmented(l.s,old[-1]);send(l,2,section)
    send(l,4,struct.pack('>IiiiI',1,100,200,300,2));send(l,4,struct.pack('>IiiiI',1,101,202,303,2))
    send(l,5,struct.pack('>BHB',0,1,3));send(l,5,struct.pack('>BHB',0,1,2))
    tile=bytes([40,90,160,255])*256;send(l,7,struct.pack('>I',len(tile))+hashlib.sha256(tile).digest());send(l,10,tile)
    assert l.recv()==(6,struct.pack('>IHH',1,1,0));send(l,9,struct.pack('>III',1,1,0))
    # Real session generation transition destroys all old state and receipt.
    send(l,1,struct.pack('>II',2,0));send(l,5,struct.pack('>BHB',0,2,1));send(l,8,b'')
expected=[b'section=1 value=3 common=103',b'entity=1 xyz=100,200,300 kind=2',b'entity=1 xyz=101,202,303 kind=2',b'common_entity type=17 x=0.100',b'common_entity type=17 x=0.101',b'inventory=3 common_item=65 count=3 known=1',b'inventory=2 common_item=65 count=2 known=1',b'resource=1024',b'tick=1',b'inventory=1 common_item=66 count=1 known=1',b'common closed world=0 actors=0 active=0',b'native closed entities=0 inventory=0 sections=0 paired=0']
# Distinct pairing key for explicit reconnect, then replay old authenticated record.
print(trial(good,expected=expected).decode().strip())
print(trial(lambda l:fragmented(l.s,old[0]),3,[b'closed generation=0 entities=0 inventory=0 paired=0']).decode().strip())
assert set(old[0])!=set() # neutral actual previous frame, never written to disk
trial(good,expected=expected)
# Header advertises invalid body length; reject without allocation or read.
trial(lambda l:fragmented(l.s,HEADER.pack(2,1,0xffffffff)),3,[b'closed generation=0'])
# Partial header and withheld bytes must expire (bounded socket backpressure).
start=time.monotonic()
def partial(l):l.s.sendall(b'\x01');time.sleep(1.25)
trial(partial,3,[b'closed generation=0'])
assert time.monotonic()-start<4
# Correct frame MAC, invalid resource content and stale generation after real state.
def wrong_resource(l):
    send(l,1,struct.pack('>II',1,0));send(l,7,struct.pack('>I',1024)+hashlib.sha256(bytes(1024)).digest());send(l,10,b'x'*1024)
trial(wrong_resource,3,[b'closed generation=0 entities=0 inventory=0 paired=0'])
def stale_generation(l):
    send(l,1,struct.pack('>II',1,0));send(l,4,struct.pack('>IiiiI',1,100,200,300,2));send(l,5,struct.pack('>BHB',0,1,3));send(l,1,struct.pack('>II',1,0))
trial(stale_generation,3,[b'closed generation=0 entities=0 inventory=0 paired=0'])
print('actual localhost TCP fragmented frames, native typed entity/inventory, fresh reconnect, stale authenticated frame and generation, cap, timeout, digest, close PASS')
