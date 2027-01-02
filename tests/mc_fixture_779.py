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
def fixture(s,visual=False,duration=15,encrypted=False,stream=False,stream_ticks=40,terrain=None,terrain_radius=4,extra_end=False,neutral_online=False,neutral_digest=None,wire_protocol=779,neutral_signed_command=False,neutral_native_extension=False,legacy_client_inventory=False,neutral_cookie_transfer=False,neutral_utf8_command=False,neutral_sign_editor=False,neutral_recipe_preferences=False,neutral_rich_links=False,neutral_notice_wake=False):
    if stream or terrain:visual=True
    if not neutral_online or wire_protocol==778:
      with s.accept()[0] as c:
        c.settimeout(4)
        assert read_packet(c)[0]==0
        assert read_packet(c)==(0,b'')
        send_frag(c,frame(0,st('{"version":{"name":"Synthetic 26.4.1 fixture","protocol":779},"players":{"max":1,"online":0},"description":{"text":"Loopback test only"}}' if wire_protocol==779 else '{"version":{"name":"Neutral 26.4 adapter","protocol":778}}')))
    with s.accept()[0] as c:
        c.settimeout(4)
        pid,handshake=read_packet(c);assert pid==0
        from io import BytesIO
        assert read_var(BytesIO(handshake).read)==wire_protocol
        name='NeutralOwner' if neutral_online else 'VoxelFixture'
        assert read_packet(c)==(0,st(name)+b'\0'*15+b'\1')
        threshold=32
        profile=b'\0'*15+b'\1'+st(name)+b'\0'+b'\0'*16+b'\0'
        if wire_protocol==777:profile=profile[:-1]
        if wire_protocol==774:profile=profile[:-17]
        if wire_protocol==767:profile=profile[:-17]+b"\1"
        if encrypted and wire_protocol in (767,774,777):
            import hashlib,select
            from io import BytesIO
            from cryptography.hazmat.primitives.asymmetric import padding,rsa
            from cryptography.hazmat.primitives.serialization import Encoding,PublicFormat
            from cryptography.hazmat.primitives.ciphers import Cipher,algorithms,modes
            key=rsa.generate_private_key(public_exponent=65537,key_size=1024)
            server=key.public_key().public_bytes(Encoding.DER,PublicFormat.SubjectPublicKeyInfo)
            nonce=bytes([1,2,3,4]);server_id="fixture"
            send_frag(c,frame(1,st(server_id)+vi(len(server))+server+vi(4)+nonce+b"\1"))
            assert not select.select([c],[],[],.08)[0], "legacy response preceded legitimate provider receipt"
            pid,reply=read_packet(c);assert pid==1
            r=BytesIO(reply);secret=key.decrypt(r.read(read_var(r.read)),padding.PKCS1v15())
            assert len(secret)==16 and key.decrypt(r.read(read_var(r.read)),padding.PKCS1v15())==nonce and not r.read()
            neutral_digest.append(format(int.from_bytes(hashlib.sha1(server_id.encode()+secret+server).digest(),"big",signed=True),"x"))
            enc=Cipher(algorithms.AES(secret),modes.CFB8(secret)).encryptor()
            dec=Cipher(algorithms.AES(secret),modes.CFB8(secret)).decryptor()
            class LegacySocket:
                def __init__(self,sock):self.sock=sock
                def recv(self,n):return dec.update(self.sock.recv(n))
                def sendall(self,b):self.sock.sendall(enc.update(b))
                def settimeout(self,t):self.sock.settimeout(t)
            c=LegacySocket(c)
            c.sendall(frame(3,vi(32))+frame(2,profile,threshold))
        elif encrypted:
            from io import BytesIO
            import hashlib,hmac
            from cryptography.hazmat.primitives.asymmetric.x25519 import X25519PrivateKey,X25519PublicKey
            from cryptography.hazmat.primitives.serialization import Encoding,PublicFormat
            from cryptography.hazmat.primitives.ciphers import Cipher,algorithms,modes
            from mc_crypto779_oracle import derive,ivs
            server_private=X25519PrivateKey.generate()
            server=server_private.public_key().public_bytes(Encoding.DER,PublicFormat.SubjectPublicKeyInfo)
            rawsalt=struct.pack('>Q',0x0123456789abcdef)
            send_frag(c,frame(1,rawsalt+st('fixture')+vi(len(server))+server+(b'\1' if neutral_online else b'\0')))
            if neutral_online:
                import select
                assert not select.select([c],[],[],.08)[0], "key response preceded provider receipt"
            pid,key_response=read_packet(c)
            assert pid==1
            r=BytesIO(key_response);n=read_var(r.read);public=r.read(n);tag=r.read(32)
            assert n==44 and len(tag)==32 and not r.read()
            shared=server_private.exchange(X25519PublicKey.from_public_bytes(public[12:]))
            salt=rawsalt+struct.pack('>QQQ',3195254534265565831,8302438179253405948,6794457759077931664)
            identity='a=fixture;b='+name;conn=identity+';protocol='+str(wire_protocol)
            uplink=derive(shared,salt,'b_to_a;'+conn,16);downlink=derive(shared,salt,'a_to_b;'+conn,16)
            vk=derive(shared,salt,'verify;'+identity,32)
            transcript=b'+'.join((struct.pack('>I',wire_protocol),rawsalt,b'\x01' if neutral_online else b'\x02',b'fixture',server,name.encode(),public))
            assert tag==hmac.new(vk,transcript,hashlib.sha256).digest()
            if neutral_online:
                import base64
                auth=derive(shared,salt,'authenticate;'+identity,32)
                digest=base64.b32hexencode(hmac.new(auth,server+b'+'+public,hashlib.sha256).digest()[:25]).decode()
                neutral_digest.append(digest)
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
        if wire_protocol!=767:assert read_packet(c,threshold)==(2,st('minecraft:mod_list')+b'\0')
        c.sendall(frame(14 if wire_protocol in (767,774) else 15,vi(1)+st('minecraft')+st('core')+st('26.4.1'),threshold))
        assert read_packet(c,threshold)==(7,b'\0')
        if neutral_cookie_transfer:
            cookie_key=st("fixture:session_only")
            # Neutral data, not a credential. Exact opaque bytes only to same
            # authenticated transport in config and play.
            c.sendall(frame(11,cookie_key+vi(3)+b"abc",threshold)+frame(0,cookie_key,threshold))
            assert read_packet(c,threshold)==(1,cookie_key+b"\1"+vi(3)+b"abc")
        if neutral_notice_wake:
            def notice(title,body):
                def nbtstr(v):
                    raw=v.encode("utf-8");return struct.pack(">H",len(raw))+raw
                def field(key,value):return b"\x08"+nbtstr(key)+nbtstr(value)
                return b"\x0a"+field("type","minecraft:notice")+field("title",title)+field("body",body)+b"\0"
            c.sendall(frame(19,notice("Configuration notice","Neutral config body"),threshold))
            time.sleep(.25) # allow explicit local no-action dismissal before finish
            registry=st("minecraft:dialog")+vi(1)+st("fixture:notice")+b"\1"+notice("Registered notice","Neutral registered body")
            c.sendall(frame(7,registry,threshold))
        if neutral_rich_links:
            c.sendall(frame(17,vi(1)+b"\1"+vi(6)+st("https://example.invalid/config"),threshold))
        if neutral_native_extension:
            cap="voxellink:capabilities/v1";notice="voxellink:hud_notice/v1"
            offer=vi(1)+vi(2)+st(cap)+st("1")+bytes([1,1])+st(notice)+st("1")+bytes([2,0])
            c.sendall(frame(1,st(cap)+offer,threshold))
            pid,reply=read_packet(c,threshold);assert pid==2
            f=BytesIO(reply)
            def text():return f.read(read_var(f.read)).decode()
            assert text()==cap and read_var(f.read)==1 and read_var(f.read)==2
            entries={}
            for _ in range(2):
                key=text();version=text();phase,required=f.read(2);entries[key]=(version,phase,required)
            assert entries=={cap:("1",1,1),notice:("1",2,0)} and not f.read()
            print("neutral opt-in native plugin capability negotiation exact PASS")

        registry=st('dimension_type' if neutral_online else 'minecraft:dimension_type')+vi(2 if extra_end else 1)+st('overworld' if neutral_online else 'fixture:dimension')+b'\1\x0a'+named_int('min_y',-64 if terrain else 0 if visual else -16)+named_int('height',384 if terrain else 128 if visual else 32)+b'\0'
        if extra_end:registry+=st('fixture:end_dimension')+b'\1\x0a'+named_int('min_y',0)+named_int('height',256)+b'\0'
        if wire_protocol==777 and legacy_client_inventory:
            tags=vi(2)+st("minecraft:item")+vi(1)+st("minecraft:fixture_items")+vi(2)+vi(163)+vi(1052)+st("minecraft:fluid")+vi(1)+st("minecraft:water")+vi(2)+vi(1)+vi(2)
            c.sendall(frame(14,tags,threshold))
        c.sendall(frame(1,st('minecraft:brand')+st('Neutral fixture'),threshold)+frame(1,st('minecraft:register')+b'fixture:diag\0fixture:other',threshold)+frame(1,st('fixture:diag')+b'config',threshold)+frame(7,registry,threshold)+frame(3,b'',threshold))
        assert read_packet(c,threshold)==(3,b'')
        join=struct.pack('>i',123)+b'\0'+vi(2 if extra_end else 1)+st('fixture:world')+(st('fixture:end') if extra_end else b'')+vi(1)+vi(terrain_radius)+vi(terrain_radius)+b'\0\1\0'+vi(0)+st('fixture:world')+vi(0)+vi(0)+b'\0\0'+vi(0)+vi(63)+(b'\1\1' if neutral_online else b'\0\0')
        if wire_protocol==777:
            join=struct.pack('>i',123)+b'\0'+vi(1)+st('fixture:world')+vi(1)+vi(terrain_radius)+vi(terrain_radius)+b'\0\1\0'+vi(0)+st('fixture:world')+struct.pack('>Q',0)+vi(0)+vi(0)+b'\0\0\0'+vi(0)+vi(63)+b'\1\1'
        if wire_protocol==767:
            join=struct.pack('>i',123)+b'\0'+vi(1)+st('fixture:world')+vi(1)+vi(terrain_radius)+vi(terrain_radius)+b'\0\1\0'+vi(0)+st('fixture:world')+struct.pack('>Q',0)+bytes([0,255,0,0,0])+vi(0)+b'\1'
        if wire_protocol==774:
            join=struct.pack('>i',123)+b'\0'+vi(1)+st('fixture:world')+vi(1)+vi(terrain_radius)+vi(terrain_radius)+b'\0\1\0'+vi(0)+st('fixture:world')+struct.pack('>Q',0)+bytes([0,255,0,0,0])+vi(0)+vi(63)+b'\1'
        if terrain:
            terrain(c,threshold,join)
            return
        # 26.4: fluid count, implicit packed word length, one biome per block.
        first=struct.pack('>HH',0,0)+b'\0'+vi(0)+b'\0'+vi(1)
        second=struct.pack('>HH',4096,0)+b'\x04'+vi(2)+vi(4)+vi(7)+struct.pack('>Q',0x1010101010101010)*256+b'\0'+vi(1)
        if wire_protocol==774:first=first[:2]+first[4:];second=second[:2]+second[4:]
        if wire_protocol==767:
            first=struct.pack('>H',0)+b'\0'+vi(0)+vi(0)+b'\0'+vi(1)+vi(0)
            second=struct.pack('>H',4096)+b'\x04'+vi(2)+vi(4)+vi(7)+vi(256)+struct.pack('>Q',0x1010101010101010)*256+b'\0'+vi(1)+vi(0)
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
        if wire_protocol==767:
            chunk=struct.pack('>ii',-2,3)+b'\x0a\0'+vi(len(sections))+sections+b'\0'*7
            tele=struct.pack('>dddffB',1.,64.,2.,90.,0.,0)+vi(42)
            send_frag(c,frame(43,join,threshold)+frame(39,chunk,threshold)+frame(64,tele,threshold))
            slots=b"".join((vi(3)+vi(36)+b"\0\0" if i==36 else vi(1)+vi(820)+b"\0\0" if i==37 else b"\0") for i in range(46))
            send_frag(c,frame(19,bytes([0,1,46])+slots+b"\0",threshold))
        elif wire_protocol==774:
            send_frag(c,frame(48,join,threshold)+frame(44,chunk,threshold)+frame(70,tele,threshold))
        elif wire_protocol==777:
            send_frag(c,frame(50,join,threshold)+frame(46,chunk,threshold)+frame(73,tele,threshold))
            if legacy_client_inventory:
                slots=b"".join((vi(3)+vi(163)+b"\0\0" if i==36 else vi(1)+vi(1052)+b"\0\0" if i==37 else b"\0") for i in range(46))
                send_frag(c,frame(18,vi(0)+vi(1)+vi(46)+slots+b"\0",threshold))

        elif stream:
            # 3x3 columns, same 8-section height (72 sections), followed by an authoritative teleport.
            columns=[struct.pack('>ii',x,z)+vi(0)+vi(len(sections))+sections+b'\0'*7 for z in range(-1,2) for x in range(-1,2)]
            send_frag(c,frame(51,join,threshold)+frame(25,st('fixture:diag')+b'play',threshold)+frame(25,st('fixture:unknown')+b'ignored',threshold)+frame(49,vi(1)+vi(7)+b'\0\1'+struct.pack('>dddffffff',1.,64.,2.,.1,.2,.3,.4,.5,.6)+vi(12)+vi(0),threshold)+frame(49,vi(128),threshold)+frame(13,b'',threshold)+b''.join(frame(47,col,threshold) for col in columns)+frame(12,vi(len(columns)),threshold)+frame(74,tele,threshold))
        else:
            send_frag(c,frame(51,join,threshold)+frame(25,st('fixture:diag')+b'play',threshold)+frame(25,st('fixture:unknown')+b'ignored',threshold)+frame(49,vi(1)+vi(7)+b'\0\1'+struct.pack('>dddffffff',1.,64.,2.,.1,.2,.3,.4,.5,.6)+vi(12)+vi(0),threshold)+frame(49,vi(128),threshold)+frame(47,chunk,threshold)+frame(74,tele,threshold))
        if neutral_native_extension:
            send_frag(c,frame(25,st("voxellink:hud_notice/v1")+vi(1)+vi(40)+st("Neutral plugin notice"),threshold))
        if neutral_signed_command or neutral_utf8_command:
            # Exact 26.4.x command-tree node schema from neutral factual codec.
            graph=vi(3)+bytes([0])+vi(1)+vi(1)+bytes([1])+vi(1)+vi(2)+st("me")+bytes([6])+vi(0)+st("action")+vi(33)+vi(0)
            send_frag(c,frame(17,graph,threshold))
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
        if neutral_online:
            # Neutral public-certificate wire proof only, synthetic signature
            # never an actual service credential.
            from cryptography.hazmat.primitives.serialization import load_der_public_key
            pid,body=read_packet(c,threshold);assert pid==(7 if wire_protocol==767 else 9 if wire_protocol==774 else 10)
            f=BytesIO(body);assert f.read(16)==struct.pack('>QQ',1,2)
            assert struct.unpack('>Q',f.read(8))[0]==1924992000123
            length=read_var(f.read);chat_key=load_der_public_key(f.read(length));assert chat_key.key_size==2048
            assert read_var(f.read)==3 and f.read(3)==b'\1\2\3' and not f.read()
        assert read_packet(c,threshold)==(0,vi(42)+(b'' if wire_protocol in (767,774) else struct.pack('>dddff',1.,64.,2.,90.,0.)))
        assert read_packet(c,threshold)==(27 if wire_protocol==767 else 30 if wire_protocol==774 else 31,struct.pack('>dddffB',1.,64.,2.,90.,0.,0))
        if wire_protocol==767:
            # 767 no client tick-end/player-loaded packet; ordinary walking
            # sends no vehicle input packet. Raw ItemStack changed slot+cursor.
            assert read_packet(c,threshold)==(14,bytes([0,1,0,36,0,0,1,0,36,0,3,36,0,0]))
            print("1.21.1 encrypted transport, legacy chunk + teleport/movement and exact raw inventory receipt PASS")
        else:
            assert read_packet(c,threshold)==(42 if wire_protocol==774 else 43,b'\x11')
            assert read_packet(c,threshold)==(12 if wire_protocol==774 else 13,b'')
            assert read_packet(c,threshold)==(43 if wire_protocol==774 else 44,b'')
        if neutral_signed_command or neutral_utf8_command:
            from cryptography.hazmat.primitives import hashes
            from cryptography.hazmat.primitives.asymmetric import padding
            pid,body=read_packet(c,threshold);assert pid==8
            f=BytesIO(body);assert f.read(read_var(f.read))==("me Grüß dich".encode("utf-8") if neutral_utf8_command else b"me neutral proof")
            stamp,salt=struct.unpack(">QQ",f.read(16))
            assert salt==0x123456789abcdef0 and read_var(f.read)==1 and f.read(read_var(f.read))==b"action"
            signature=f.read(256);assert f.read()==b"\0\0\0\0\1"
            value="Grüß dich".encode("utf-8") if neutral_utf8_command else b"neutral proof"
            signed=struct.pack(">I",1)+b"\0"*15+b"\1"+struct.pack(">QQ",1,2)+struct.pack(">IQQI",0,salt,stamp//1000,len(value))+value+struct.pack(">I",0)
            chat_key.verify(signature,signed,padding.PKCS1v15(),hashes.SHA256())
            print("neutral encrypted signed-command packet and independent RSA verification PASS")
        if legacy_client_inventory:
            assert read_packet(c,threshold)==(18,bytes([0,1,0,36,0,0,1,0,36,0,1])+vi(163)+bytes([3,0,0]))
            print("independent 26.3 actual old item ordinal/cursor hash packet PASS")
        if neutral_notice_wake:
            abilities=b"\0"+struct.pack(">ff",.05,.1)
            sleep=vi(123)+bytes([6,20,2,255])
            c.sendall(frame(144,vi(1),threshold)+frame(66,abilities,threshold)+frame(102,sleep,threshold))
            assert read_packet(c,threshold)==(42,vi(123)+b"\0\0")
            c.sendall(frame(102,vi(123)+bytes([6,20,0,255]),threshold)+frame(143,b"",threshold))
            for expected in (31,43,13):
                assert read_packet(c,threshold)[0]==expected
            print("neutral actual registered dialog and ordinary wake packet PASS")
        if neutral_rich_links:
            # Actual observed optional structured component, no locally known hash.
            rich=vi(2)+vi(9)+vi(1)+vi(0)+vi(52)+vi(0)
            slots=b"".join(rich if i==9 else b"\0" for i in range(46))
            links=vi(2)+b"\0\x08\0\x06Custom"+st("https://example.invalid/play")+b"\1"+vi(6)+st("javascript:invalid")
            c.sendall(frame(141,links,threshold)+frame(19,vi(0)+vi(1)+vi(46)+slots+b"\0",threshold))
            def next_click():
                for _ in range(40):
                    pid,body=read_packet(c,threshold)
                    if pid==18:return body
                    assert pid in (31,43,13)
                raise AssertionError("missing deliberate rich click")
            assert next_click()==bytes([0,1,0,9,0,0,0,0])
            c.sendall(frame(21,vi(0)+vi(2)+struct.pack(">h",9)+b"\0",threshold)+frame(99,rich,threshold))
            assert next_click()==bytes([0,2,0,10,0,0,0,1,9,2,0,0])
            c.sendall(frame(21,vi(0)+vi(3)+struct.pack(">h",10)+rich,threshold)+frame(99,b"\0",threshold))
            # Keep socket open while client observes both actual receipts.
            for _ in range(6):
                pid,body=read_packet(c,threshold);assert pid in (31,43,13)
            print("neutral exact prior-only rich pickup/deposit and server link update PASS")
        if neutral_recipe_preferences:
            recipe=bytes.fromhex("022a000104af01054b04000004a1030000010103af01b101032b0102010204af0104af01054b04000004a1030803000001")
            # Actual hand slot content and server OpenBook, no local creation.
            book=bytes.fromhex("09526177207469746c65010a53616665207469746c650e4e65757472616c20617574686f72010208000c4e65757472616c20706167650008000852617720706167650108000d46696c7465726564207061676501")
            slots=b"".join((vi(1)+vi(1397)+vi(1)+vi(0)+vi(58)+book if i==36 else b"\0") for i in range(46))
            c.sendall(frame(78,b"\0"*8,threshold)+frame(76,recipe,threshold)+frame(19,vi(0)+vi(1)+vi(46)+slots+b"\0",threshold)+frame(60,b"\0",threshold))
            assert read_packet(c,threshold)==(47,b"\0\1\1")
            assert read_packet(c,threshold)==(48,vi(42))
            c.sendall(frame(78,b"\1\1"+b"\0"*6,threshold))
            assert read_packet(c,threshold)==(47,b"\0\0\1")
            print("neutral actual recipe settings 47/78 and highlighted seen 48 PASS")
        if neutral_sign_editor:
            # After baseline admission place the player near a loaded neutral
            # server-observed block entity and offer exactly its front face.
            position=struct.pack(">Q",((-31&0x3ffffff)<<38)|((48&0x3ffffff)<<12))
            def nbtstr(v):
                raw=v.encode("utf-8");return struct.pack(">H",len(raw))+raw
            def literal_tag(line):
                return b"\x0a\x0a"+nbtstr("front_text")+b"\x09"+nbtstr("messages")+b"\x08"+struct.pack(">I",4)+nbtstr(line)+nbtstr("")+nbtstr("")+nbtstr("")+b"\0\0"
            teleport=vi(43)+struct.pack(">ddddddffi",-31.,1.,48.,0.,0.,0.,90.,0.,0)
            c.sendall(frame(74,teleport,threshold)+frame(7,position+vi(7)+literal_tag("Original"),threshold)+frame(62,position+b"\1",threshold))
            assert read_packet(c,threshold)==(0,vi(43)+struct.pack(">dddff",-31.,1.,48.,90.,0.))
            assert read_packet(c,threshold)==(62,position+st("Edited")+st("Grüße")+st("")+st("")+b"\1")
            # Server retains original metadata until actual authoritative update.
            c.sendall(frame(7,position+vi(7)+literal_tag("Edited"),threshold))
            print("neutral exact sign update 62 and server metadata correction PASS")
        if neutral_cookie_transfer:
            c.sendall(frame(22,cookie_key,threshold));assert read_packet(c,threshold)==(21,cookie_key+b"\1"+vi(3)+b"abc")
            c.sendall(frame(123,cookie_key+vi(2)+b"xy",threshold)+frame(22,cookie_key,threshold))
            assert read_packet(c,threshold)==(21,cookie_key+b"\1"+vi(2)+b"xy")
            c.sendall(frame(133,st("fixture.example")+vi(25566),threshold))
            # The ordinary authenticated socket is closed by this controlled
            # peer. No automatic transfer or cookie forwarding should occur.
            print("neutral same-session cookie replacement and transfer offer sent")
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
        errors=[];neutral_digest=[]
        def run():
            try:fixture(s,'--visual' in sys.argv[2:],encrypted='--encrypted' in sys.argv[2:],stream='--stream' in sys.argv[2:],stream_ticks=200 if '--long' in sys.argv[2:] else 40,neutral_online='--neutral-online' in sys.argv[2:],neutral_digest=neutral_digest,wire_protocol=767 if "--protocol-767" in sys.argv[2:] else 774 if "--protocol-774" in sys.argv[2:] else 777 if "--protocol-777" in sys.argv[2:] else 778 if "--protocol-778" in sys.argv[2:] else 779,neutral_signed_command="--neutral-signed-command" in sys.argv[2:],neutral_native_extension="--neutral-native-extension" in sys.argv[2:],legacy_client_inventory="--legacy-client-inventory" in sys.argv[2:],neutral_cookie_transfer="--neutral-cookie-transfer" in sys.argv[2:],neutral_utf8_command="--neutral-utf8-command" in sys.argv[2:],neutral_sign_editor="--neutral-sign-editor" in sys.argv[2:],neutral_recipe_preferences="--neutral-recipe-preferences" in sys.argv[2:],neutral_rich_links="--neutral-rich-links" in sys.argv[2:],neutral_notice_wake="--neutral-notice-wake" in sys.argv[2:])
            except Exception as e: errors.append(e)
        t=threading.Thread(target=run,daemon=True);t.start()
        p=subprocess.run([sys.argv[1],str(s.getsockname()[1])]+(['stream'] if '--stream' in sys.argv[2:] else ['visual'] if '--visual' in sys.argv[2:] else [])+(['long'] if '--long' in sys.argv[2:] else [])+(['778-dial'] if '--neutral-preconnected' in sys.argv[2:] else ['767'] if '--protocol-767' in sys.argv[2:] else ['774'] if '--protocol-774' in sys.argv[2:] else ['778'] if '--protocol-778' in sys.argv[2:] else ['777'] if '--protocol-777' in sys.argv[2:] else [])+(['utf8-command'] if '--neutral-utf8-command' in sys.argv[2:] else ['signed-command'] if '--neutral-signed-command' in sys.argv[2:] else [])+(['native-extension'] if '--neutral-native-extension' in sys.argv[2:] else [])+(['cookie-transfer'] if '--neutral-cookie-transfer' in sys.argv[2:] else [])+(['sign-editor'] if '--neutral-sign-editor' in sys.argv[2:] else [])+(['recipe-preferences'] if '--neutral-recipe-preferences' in sys.argv[2:] else [])+(['rich-links'] if '--neutral-rich-links' in sys.argv[2:] else [])+(['notice-wake'] if '--neutral-notice-wake' in sys.argv[2:] else []),timeout=25 if '--long' in sys.argv[2:] else 10,capture_output='--neutral-online' in sys.argv[2:],text='--neutral-online' in sys.argv[2:])
        t.join(timeout=6)
        assert not t.is_alive(), 'fixture unfinished'
        if errors:
            if p.stderr: print(p.stderr,file=sys.stderr,end='')
            raise errors[0]
        if '--neutral-online' in sys.argv[2:]:
            print(p.stdout,end='')
            if p.stderr: print(p.stderr,file=sys.stderr,end='')
            assert len(neutral_digest)==1 and ('NEUTRAL_DIGEST '+neutral_digest[0]) in p.stdout
            print('independent neutral authenticate=true digest and transcript exact')
        assert p.returncode==0
if __name__=='__main__':main()
