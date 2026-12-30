#!/usr/bin/env python3
"""Independent, bounded synthetic protocol 779 TCP fixture; never a Mojang server."""
import socket, struct, zlib, threading, subprocess, sys, argparse, ipaddress, time, math
def vi(v):
    assert 0<=v<=0xffffffff
    b=bytearray()
    while v>127:
        b.append((v&127)|128);v>>=7
    return bytes(b)+bytes([v])
def st(s):
    b=s.encode();return vi(len(b))+b
def frame(pid,p=b'',compression=None):
    raw=vi(pid)+p
    if compression is not None:
        raw=(vi(len(raw))+zlib.compress(raw) if len(raw)>=compression else b'\0'+raw)
    return vi(len(raw))+raw
def recv_exact(c,n):
    b=bytearray()
    while len(b)<n:
        p=c.recv(n-len(b))
        if not p: raise RuntimeError("EOF")
        b.extend(p)
    return bytes(b)
def read_var(read):
    n=0
    for i in range(5):
        b=read(1)[0];n|=(b&127)<<(7*i)
        if b<128:return n
    raise RuntimeError("bad VarInt")
def read_packet(c,compression=None):
    n=read_var(lambda k:recv_exact(c,k));assert 0<n<2097152
    from io import BytesIO
    f=BytesIO(recv_exact(c,n))
    if compression is not None:
        size=read_var(f.read)
        if size:
            data=zlib.decompress(f.read());assert len(data)==size and size>=compression
            f=BytesIO(data)
        else:
            assert len(f.getbuffer())-f.tell()<compression
    pid=read_var(f.read)
    return pid,f.read()
def send_frag(c,b):
    # Real TCP transport, split both frame and VarInt boundaries.
    for i in range(0,len(b),17):c.sendall(b[i:i+17])
def named_int(name,v):
    a=name.encode();return b'\x03'+struct.pack('>H',len(a))+a+struct.pack('>i',v)
def fixture(s,visual=False,duration=15,encrypted=False,stream=False,stream_ticks=40,terrain=None,terrain_radius=4):
    if stream or terrain:visual=True
    with s.accept()[0] as c:
        c.settimeout(4)
        assert read_packet(c)[0]==0
        assert read_packet(c)==(0,b'')
        send_frag(c,frame(0,st('{"version":{"name":"Synthetic 26.4.1 fixture","protocol":779},"players":{"max":1,"online":0},"description":{"text":"Loopback test only"}}')))
    with s.accept()[0] as c:
        c.settimeout(4)
        assert read_packet(c)[0]==0
        assert read_packet(c)==(0,st('VoxelFixture')+b'\0'*15+b'\1')
        threshold=32
        profile=b'\0'*15+b'\1'+st('VoxelFixture')+b'\0'+b'\0'*16+b'\0'
        if encrypted:
            from io import BytesIO
            import hashlib,hmac
            from cryptography.hazmat.primitives.asymmetric.x25519 import X25519PrivateKey,X25519PublicKey
            from cryptography.hazmat.primitives.serialization import Encoding,PublicFormat
            from cryptography.hazmat.primitives.ciphers import Cipher,algorithms,modes
            from mc_crypto779_oracle import derive,ivs
            server_private=X25519PrivateKey.generate()
            server=server_private.public_key().public_bytes(Encoding.DER,PublicFormat.SubjectPublicKeyInfo)
            rawsalt=struct.pack('>Q',0x0123456789abcdef)
            send_frag(c,frame(1,rawsalt+st('fixture')+vi(len(server))+server+b'\0'))
            pid,key_response=read_packet(c)
            assert pid==1
            r=BytesIO(key_response);n=read_var(r.read);public=r.read(n);tag=r.read(32)
            assert n==44 and len(tag)==32 and not r.read()
            shared=server_private.exchange(X25519PublicKey.from_public_bytes(public[12:]))
            salt=rawsalt+struct.pack('>QQQ',3195254534265565831,8302438179253405948,6794457759077931664)
            identity='a=fixture;b=VoxelFixture';conn=identity+';protocol=779'
            uplink=derive(shared,salt,'b_to_a;'+conn,16);downlink=derive(shared,salt,'a_to_b;'+conn,16)
            vk=derive(shared,salt,'verify;'+identity,32)
            transcript=b'+'.join((struct.pack('>I',779),rawsalt,b'\x02',b'fixture',server,b'VoxelFixture',public))
            assert tag==hmac.new(vk,transcript,hashlib.sha256).digest()
            iv=ivs(tag)
            enc=Cipher(algorithms.AES(downlink),modes.CFB8(iv[:16])).encryptor()
            dec=Cipher(algorithms.AES(uplink),modes.CFB8(iv[16:])).decryptor()
            # Deliberately coalesce the plaintext switch and first encrypted frame.
            c.sendall(frame(3,vi(32))+frame(6,b'\3')+enc.update(frame(2,profile,threshold)))
            assert read_packet(c)==(5,b'')
            class CryptSocket:
                def __init__(self,sock):self.sock=sock
                def recv(self,n):return dec.update(self.sock.recv(n))
                def sendall(self,b):self.sock.sendall(enc.update(b))
                def settimeout(self,t):self.sock.settimeout(t)
            c=CryptSocket(c)
        else:
            c.sendall(frame(3,vi(32))+frame(6,b'\2'))
            assert read_packet(c)==(5,b'')
            send_frag(c,frame(2,profile,threshold))
        assert read_packet(c,threshold)==(3,b'')
        assert read_packet(c,threshold)[0]==0
        assert read_packet(c,threshold)==(2,st('minecraft:brand')+st('VoxelLink3DS'))
        assert read_packet(c,threshold)==(2,st('minecraft:mod_list')+b'\0')
        c.sendall(frame(15,vi(1)+st('minecraft')+st('core')+st('26.4.1'),threshold))
        assert read_packet(c,threshold)==(7,b'\0')
        registry=st('minecraft:dimension_type')+vi(1)+st('fixture:dimension')+b'\1\x0a'+named_int('min_y',-64 if terrain else 0 if visual else -16)+named_int('height',384 if terrain else 128 if visual else 32)+b'\0'
        c.sendall(frame(7,registry,threshold)+frame(3,b'',threshold))
        assert read_packet(c,threshold)==(3,b'')
        join=struct.pack('>i',123)+b'\0'+vi(1)+st('fixture:world')+vi(1)+vi(terrain_radius)+vi(terrain_radius)+b'\0\1\0'+vi(0)+st('fixture:world')+vi(0)+vi(0)+b'\0\0'+vi(0)+vi(63)+b'\0\0'
        if terrain:
            terrain(c,threshold,join)
            return
        # 26.4: fluid count, implicit packed word length, one biome per block.
        first=struct.pack('>HH',0,0)+b'\0'+vi(0)+b'\0'+vi(1)
        second=struct.pack('>HH',4096,0)+b'\x04'+vi(2)+vi(4)+vi(7)+struct.pack('>Q',0x1010101010101010)*256+b'\0'+vi(1)
        sections=first+second
        if visual:
            def packed_section(section_y):
                ids=[]
                for y in range(16):
                    gy=section_y*16+y
                    for z in range(16):
                        for x in range(16):
                            value=1 if gy==63 else 2 if (64<=gy<=68 and x in (4,12) and z in (4,12)) else 0
                            ids.append(value)
                if not any(ids):
                    return first
                words=[sum(ids[i+j]<<(4*j) for j in range(16)) for i in range(0,4096,16)]
                return struct.pack('>HH',sum(v!=0 for v in ids),0)+b'\x04'+vi(3)+vi(0)+vi(4)+vi(7)+b''.join(struct.pack('>Q',w) for w in words)+b'\0'+vi(1)
            sections=b''.join(packed_section(y) for y in range(8))
        chunk=struct.pack('>ii',0 if visual else -2,0 if visual else 3)+vi(0)+vi(len(sections))+sections+b'\0'*7
        tele=vi(42)+struct.pack('>ddddddffi',8. if visual else 1.,64.,8. if visual else 2.,0.,0.,0.,0. if visual else 90.,10. if visual else 0.,0)
        if stream:
            # 3x3 columns, same 8-section height (72 sections), followed by an authoritative teleport.
            columns=[struct.pack('>ii',x,z)+vi(0)+vi(len(sections))+sections+b'\0'*7 for z in range(-1,2) for x in range(-1,2)]
            send_frag(c,frame(51,join,threshold)+frame(13,b'',threshold)+b''.join(frame(47,col,threshold) for col in columns)+frame(12,vi(len(columns)),threshold)+frame(74,tele,threshold))
        else:
            send_frag(c,frame(51,join,threshold)+frame(47,chunk,threshold)+frame(74,tele,threshold))
        if visual:
            c.settimeout(4)
            end=time.monotonic()+duration
            confirmed=loaded=movement=False
            while time.monotonic()<end:
                try: packet,payload=read_packet(c,threshold)
                except socket.timeout: break
                except RuntimeError as err:
                    if str(err)=="EOF":break
                    raise
                if packet==0: confirmed|=payload==vi(42)+struct.pack('>dddff',8.,64.,8.,0.,10.)
                elif packet==44: loaded|=payload==b''
                elif packet==31 and len(payload)==33:
                    x,y,z,yaw,pitch,flags=struct.unpack('>dddffB',payload)
                    movement|=all(math.isfinite(v) for v in (x,y,z,yaw,pitch)) and flags<=3
                if confirmed and loaded and movement:
                    print('visual synthetic fixture: confirmed teleport, loaded, movement',flush=True)
                    if stream:
                        # Update marked cell in chunk 0,0 and two positions in section 4.
                        pos=lambda x,y,z:((x&0x3ffffff)<<38)|((z&0x3ffffff)<<12)|(y&0xfff)
                        updates=frame(9,struct.pack('>Q',pos(2,64,3))+vi(7),threshold)
                        # Section X=0, Z=0, Y=4. Local X/Z/Y packed in low 12 bits.
                        updates+=frame(87,struct.pack('>Q',4)+vi(2)+vi((4<<12)|(3<<8)|(3<<4)|0)+vi((7<<12)|(3<<8)|(4<<4)|0),threshold)
                        # Corner unload/reload, with authoritative no-stale-object semantics.
                        updates+=frame(39,struct.pack('>ii',-1,-1),threshold)
                        # Authoritative basic entity spawn and relative endpoint, held slot and complete component-free inventory.
                        updates+=frame(1,vi(9)+b'\0'*16+vi(7)+struct.pack('>ddd',5.,64.,6.)+b'\0\0\0\0'+vi(0),threshold)
                        updates+=frame(55,vi(9)+vi(1)+struct.pack('>hhh',4096,0,8192),threshold)
                        updates+=frame(108,vi(2),threshold)
                        updates+=frame(19,vi(0)+vi(4)+vi(2)+vi(3)+vi(7)+b'\0\0'+b'\0\0',threshold)
                        updates+=frame(21,vi(0)+vi(5)+struct.pack('>h',1)+vi(1)+vi(4)+b'\0\0',threshold)

                        send_frag(c,updates)
                        time.sleep(.15)
                        send_frag(c,frame(47,columns[0],threshold))
                        # 40 ticks over two seconds with irregular 40/60ms pacing.
                        # Read ordinary movement packets, not a scripted outbound flood.
                        move_count=0;limit=time.monotonic()+min(duration,stream_ticks*.1+2)
                        c.settimeout(.3)
                        while time.monotonic()<limit and move_count<stream_ticks:
                            try:pid,body=read_packet(c,threshold)
                            except socket.timeout:continue
                            except RuntimeError as err:
                                if str(err)=='EOF':break
                                raise
                            if pid==31 and len(body)==33:
                                vals=struct.unpack('>dddffB',body)
                                if all(math.isfinite(v) for v in vals[:5]) and vals[5]<=3:
                                    move_count+=1
                                    # A bounded update stream tied to received movement ticks.
                                    if move_count%10==0:
                                        c.sendall(frame(46,struct.pack('>q',move_count),threshold))
                                    if move_count%20==0 and move_count<stream_ticks:
                                        c.sendall(frame(9,struct.pack('>Q',pos(-11,64,-11))+vi(7 if move_count%40 else 4),threshold))
                                    if move_count%80==0 and move_count<stream_ticks:
                                        c.sendall(frame(39,struct.pack('>ii',-1,-1),threshold)+frame(47,columns[0],threshold))
                        print('stream fixture post-update movement packets='+str(move_count),flush=True)
                        if move_count<stream_ticks:raise RuntimeError('insufficient sustained movement')
                        return
                    # Hold the authorized test connection briefly without sending arbitrary game traffic.
                    time.sleep(min(2,max(0,end-time.monotonic())))
                    return
            raise RuntimeError('visual fixture missing expected client signals')
        assert read_packet(c,threshold)==(0,vi(42)+struct.pack('>dddff',1.,64.,2.,90.,0.))
        assert read_packet(c,threshold)==(31,struct.pack('>dddffB',1.,64.,2.,90.,0.,0))
        assert read_packet(c,threshold)==(43,b'\x11')
        assert read_packet(c,threshold)==(13,b'')
        assert read_packet(c,threshold)==(44,b'')
        print('server fixture validated all client wire replies')
def main():
    if len(sys.argv)>1 and sys.argv[1]=='--serve-fixture':
        parser=argparse.ArgumentParser()
        parser.add_argument('--serve-fixture',action='store_true')
        parser.add_argument('--bind',default='127.0.0.1')
        parser.add_argument('--port',type=int,default=25565)
        parser.add_argument('--visual',action='store_true')
        parser.add_argument('--stream',action='store_true')
        parser.add_argument('--stream-ticks',type=int,default=200)
        parser.add_argument('--duration',type=int,default=15)
        args=parser.parse_args()
        address=ipaddress.IPv4Address(args.bind)
        allowed=any(address in ipaddress.IPv4Network(net) for net in ('127.0.0.0/8','10.0.0.0/8','172.16.0.0/12','192.168.0.0/16'))
        if not allowed or not 1<=args.port<=65535 or not 1<=args.duration<=60 or not 40<=args.stream_ticks<=1200:
            parser.error('fixture must bind explicitly to a private/loopback IPv4, bounded port/duration')
        with socket.socket() as sock:
            sock.bind((str(address),args.port));sock.listen(1);sock.settimeout(20)
            print('Synthetic fixture ready at '+args.bind+':'+str(args.port),flush=True)
            fixture(sock,args.visual,args.duration,stream=args.stream,stream_ticks=args.stream_ticks)
        return
    with socket.socket() as s:
        s.bind(('127.0.0.1',0));s.listen(1);s.settimeout(5)
        errors=[]
        def run():
            try:fixture(s,'--visual' in sys.argv[2:],encrypted='--encrypted' in sys.argv[2:],stream='--stream' in sys.argv[2:],stream_ticks=200 if '--long' in sys.argv[2:] else 40)
            except Exception as e: errors.append(e)
        t=threading.Thread(target=run,daemon=True);t.start()
        p=subprocess.run([sys.argv[1],str(s.getsockname()[1])]+(['stream'] if '--stream' in sys.argv[2:] else ['visual'] if '--visual' in sys.argv[2:] else [])+(['long'] if '--long' in sys.argv[2:] else []),timeout=25 if '--long' in sys.argv[2:] else 10)
        t.join(timeout=6)
        assert not t.is_alive(), 'fixture unfinished'
        if errors: raise errors[0]
        assert p.returncode==0
if __name__=='__main__':main()
