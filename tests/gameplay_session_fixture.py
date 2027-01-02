#!/usr/bin/env python3
"""Private loopback original fixture: exact bounded actions + independent server updates."""
import socket,struct,threading,subprocess,sys
from mc_fixture_779 import fixture,frame,vi,read_packet,send_frag
from mc_terrain_fixture import section,action_receipt

def slot(item,count=1):
    return vi(count)+vi(item)+b'\0\0' if count else b'\0'
def pos(x,y,z):
    return struct.pack('>Q',((x&0x3ffffff)<<38)|((z&0x3ffffff)<<12)|(y&0xfff))
def main_peer(c,threshold,join):
    def send(pid,p=b''):send_frag(c,frame(pid,p,threshold))
    def expect(pid,body=None):
        for _ in range(24):
            p,b=read_packet(c,threshold)
            if p==pid:
                if body is not None:assert b==body,(pid,b.hex(),body.hex())
                return b
            assert p in (0,11,31,43,44),p
        raise AssertionError('missing expected action')
    blocks=[]
    for sy in range(-4,20):
        ids=[0]*4096
        if sy==3:
            for z in range(16):
                for x in range(16):ids[(15*16+z)*16+x]=4
        if sy==4:
            ids[(1*16+10)*16+8]=7
            ids[(1*16+12)*16+8]=7
        blocks.append(section(ids))
    data=b''.join(blocks)
    chunk=struct.pack('>ii',0,0)+vi(0)+vi(len(data))+data+b'\0'*7
    send(51,join);send(47,chunk)
    send(74,vi(42)+struct.pack('>ddddddffi',8.5,64.,8.5,0.,0.,0.,0.,0.,0))
    send(107,struct.pack('>f',18.5)+vi(15)+struct.pack('>f',2.))
    send(108,vi(2))
    inventory=[slot(0,0)]*46;inventory[9]=slot(2,5);inventory[10]=slot(4,2);inventory[11]=slot(4,3);inventory[12]=slot(4,1);inventory[13]=slot(9,1);inventory[36]=slot(3,8)
    send(19,vi(0)+vi(4)+vi(46)+b''.join(inventory)+slot(0,0))
    send(1,vi(9)+b'\0'*16+vi(7)+struct.pack('>ddd',9.5,64.,9.5)+b'\0\0\0\0'+vi(0))
    expect(54,b'\0\x01');send(108,vi(1))
    # Pickup slot 9, server authoritative removal and cursor update.
    expect(18,bytes([0,4,0,9,0,0,1,0,9,0,1,2,5,0,0]))
    send(21,vi(0)+vi(5)+struct.pack('>h',9)+slot(0,0));send(99,slot(2,5))
    # Left click swaps a different complete item stack; server decides actual state.
    expect(18,bytes([0,5,0,10,0,0,1,0,10,1,2,5,0,0,1,4,2,0,0]))
    send(21,vi(0)+vi(6)+struct.pack('>h',10)+slot(2,5));send(99,slot(4,2))
    inventory[9]=slot(0,0);inventory[10]=slot(2,5)
    # Exact neutral item4 max=4. Partial merge then full cursor retirement.
    expect(18,bytes([0,6,0,11,0,0,1,0,11,1,4,4,0,0,1,4,1,0,0]))
    send(21,vi(0)+vi(7)+struct.pack('>h',11)+slot(4,4));send(99,slot(4,1))
    expect(18,bytes([0,7,0,12,0,0,1,0,12,1,4,2,0,0,0]))
    send(21,vi(0)+vi(8)+struct.pack('>h',12)+slot(4,2));send(99,slot(0,0))
    inventory[11]=slot(4,4);inventory[12]=slot(4,2)
    # Secondary click half pickup then single placement back, no echo.
    expect(18,bytes([0,8,0,12,1,0,1,0,12,1,4,1,0,0,1,4,1,0,0]))
    expect(18,bytes([0,8,0,12,1,0,1,0,12,1,4,2,0,0,0]))
    # Valid hashes: this peer intentionally sends no new state or cursor packet.
    expect(18,bytes([0,8,0,36,0,0,1,0,36,0,1,3,8,0,0]))
    expect(18,bytes([0,8,0,36,0,0,1,0,36,1,3,8,0,0,0]))
    # Neutral 2x2 input: peer owns result; no recipe output prediction.
    expect(18,bytes([0,8,0,13,0,0,1,0,13,0,1,9,1,0,0]))
    expect(18,bytes([0,8,0,1,0,0,1,0,1,1,9,1,0,0,0]))
    send(21,vi(0)+vi(9)+struct.pack('>h',0)+slot(10,4))
    expect(18,bytes([0,9,0,1,0,0,1,0,1,0,1,9,1,0,0]))
    send(21,vi(0)+vi(10)+struct.pack('>h',0)+slot(0,0))
    expect(18,bytes([0,10,0,13,0,0,1,0,13,1,9,1,0,0,0]))
    # Same controlled recipe input; actual peer validates result consumption fields.
    expect(18,bytes([0,10,0,13,0,0,1,0,13,0,1,9,1,0,0]))
    expect(18,bytes([0,10,0,1,0,0,1,0,1,1,9,1,0,0,0]))
    send(21,vi(0)+vi(11)+struct.pack('>h',0)+slot(10,4))
    expect(18,bytes([0,11,0,0,0,0,2,0,0,0,0,1,0,1,10,4,0,0]))
    expect(18,bytes([0,11,0,13,0,0,1,0,13,1,10,4,0,0,0]))
    inventory[13]=slot(10,4)
    # Four one-count inputs, actual neutral shaped result supplied by peer.
    expect(18,bytes([0,11,0,13,0,0,1,0,13,0,1,10,4,0,0]))
    for slot_id in range(1,5):
        remaining=4-slot_id
        body=bytes([0,11,0,slot_id,1,0,1,0,slot_id,1,10,1,0,0])
        body+=bytes([1,10,remaining,0,0]) if remaining else bytes([0])
        expect(18,body)
    send(21,vi(0)+vi(12)+struct.pack('>h',0)+slot(12,1))
    expect(18,bytes([0,12,0,0,0,0,5,0,0,0,0,1,0,0,2,0,0,3,0,0,4,0,1,12,1,0,0]))
    expect(18,bytes([0,12,0,13,0,0,1,0,13,1,12,1,0,0,0]))
    inventory[13]=slot(12,1)
    # Explicit human-intent analogue only, exact fixed neutral target.
    start=expect(41);assert start==bytes([0])+pos(8,65,10)+bytes([2,1])
    assert action_receipt(41,start,{(0,0)})==1;send(5,vi(1))
    finish=expect(41);assert finish==bytes([3])+pos(8,65,10)+bytes([2,2])
    assert action_receipt(41,finish,{(0,0)})==2
    # ACK precedes mutation to prove independence.
    send(5,vi(2))
    expect(46,b'') # test asks punch only after seeing receipt; then server changes world.
    send(9,pos(8,65,10)+vi(0))
    use=expect(66);assert action_receipt(66,use,{(0,0)})==3
    assert use[:10]==bytes([0])+pos(8,65,12)+bytes([2])
    send(5,vi(3));send(9,pos(8,65,11)+vi(4))
    expect(1,vi(9));send(79,vi(1)+vi(9))
    # Ordinary user drop selected hotbar: peer emits actual slot correction and
    # later pickup event/slot restoration; no client inventory speculation.
    expect(54,b'\0\0');send(108,vi(0));send(21,vi(0)+vi(12)+struct.pack('>h',36)+slot(3,8));send(99,slot(0,0))
    expect(41,bytes([5])+b'\0'*10)
    send(21,vi(0)+vi(13)+struct.pack('>h',36)+slot(3,7))
    send(128,vi(123)+vi(321)+vi(1))
    send(21,vi(0)+vi(14)+struct.pack('>h',36)+slot(3,8))
    expect(46,b'')
    # Server-opened menu of unknown type: inspection only, no guessed slot rules.
    send(61,vi(4)+vi(2)+b'\x08'+struct.pack('>H',5)+b'Chest')
    chest=[slot(0,0)]*54;chest[53]=slot(7,3)
    send(19,vi(4)+vi(1)+vi(54)+b''.join(chest)+slot(0,0))
    inventory[36]=slot(3,9)
    send(19,vi(0)+vi(15)+vi(46)+b''.join(inventory)+slot(0,0))
    expect(19,vi(4))
    # Exact generic 9x1 storage + 36 player slots. Ordinary click paths use
    # the real server window ID and actual state, with no manufactured echo.
    send(61,vi(5)+vi(0)+b'\x08'+struct.pack('>H',5)+b'Chest')
    chest=[slot(0,0)]*45;chest[0]=slot(2,5)
    send(19,vi(5)+vi(2)+vi(45)+b''.join(chest)+slot(0,0))
    expect(18,bytes([5,2,0,0,0,0,1,0,0,0,1,2,5,0,0]))
    expect(18,bytes([5,2,0,36,0,0,1,0,36,1,2,5,0,0,0]))
    send(21,vi(5)+vi(3)+struct.pack('>h',36)+slot(2,5));send(99,slot(0,0))
    expect(18,bytes([5,3,0,36,0,1,2,0,0,1,2,5,0,0,0,36,0,0]))
    expect(18,bytes([5,3,0,0,1,2,2,0,0,0,0,37,1,2,5,0,0,0]))
    send(21,vi(5)+vi(4)+struct.pack('>h',37)+slot(2,5))
    expect(19,vi(5))
    # Server-owned ordinary system chat; no outbound unsigned chat.
    send(125,b'\x08'+struct.pack('>H',15)+b'Fixture success'+b'\0')
    print('PASS peer: held, pickup, dig start/finish receipt, removal, placement, attack, menu close, chat',flush=True)
    c.shutdown(socket.SHUT_WR)

def main():
    with socket.socket() as sock:
        sock.bind(('127.0.0.1',0));sock.listen(1);sock.settimeout(8);errors=[]
        def run():
            try:fixture(sock,terrain=main_peer)
            except Exception as e:errors.append(e)
        t=threading.Thread(target=run,daemon=True);t.start()
        p=subprocess.run([sys.argv[1],str(sock.getsockname()[1])],timeout=20)
        t.join(timeout=8)
        if errors:raise errors[0]
        assert not t.is_alive() and p.returncode==0
if __name__=='__main__':main()
