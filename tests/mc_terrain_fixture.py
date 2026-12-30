#!/usr/bin/env python3
"""Owned synthetic 779 terrain workload; no real server or copied assets."""
import argparse, ipaddress, json, math, select, socket, struct, subprocess, threading, time
from io import BytesIO
from collections import Counter
from mc_fixture_779 import fixture, frame, vi, read_packet, read_var

def section(ids):
    unique=sorted(set(ids)); count=len(ids)-ids.count(0)
    if len(unique)==1:
        return struct.pack('>HH',count,0)+b'\0'+vi(unique[0])+b'\0'+vi(1)
    bits=max(4,(len(unique)-1).bit_length());lookup={s:i for i,s in enumerate(unique)}
    per=64//bits
    words=[sum(lookup[v]<<(bits*j) for j,v in enumerate(ids[i:i+per])) for i in range(0,4096,per)]
    return struct.pack('>HH',count,0)+bytes([bits])+vi(len(unique))+b''.join(vi(v) for v in unique)+b''.join(struct.pack('>Q',w) for w in words)+b'\0'+vi(1)

def light(section_y=8,value=15):
    bit=section_y+5;mask=bytearray(bit//8+1);mask[bit//8]=1<<(bit%8)
    return vi(len(mask))+mask+b'\0\0\0'+vi(1)+vi(2048)+bytes([value*17])*2048+b'\0'

def column(cx,cz,metrics):
    heights=[];trees=set()
    mode=((cx//3)*3+cz//3)%5
    for z in range(16):
        for x in range(16):
            gx,gz=cx*16+x,cz*16+z
            h=63+round(2*math.sin(gx/21)+2*math.cos(gz/19)-2)
            if mode==3:h+=round(18*max(0,math.sin(gx/37)*math.cos(gz/37)))
            if abs(cx)<=1 and abs(cz)<=1:h=63
            heights.append(h)
            if mode==1 and (gx*19+gz*37)%109==0 and 2<=x<14 and 2<=z<14:trees.add((x,z))
    parts=[]
    for sy in range(-4,20):
        lo=sy*16;hi=lo+15
        if lo>max(heights)+8:ids=[0]*4096
        elif hi<min(heights)-8 and not (-32<=lo<=32):ids=[4]*4096
        else:
            ids=[]
            for y in range(lo,hi+1):
                for z in range(16):
                    for x in range(16):
                        gx,gz=cx*16+x,cz*16+z;h=heights[z*16+x];d=h-y
                        v=0 if d<0 else 7 if d==0 else 5 if d<4 else 4
                        if mode==2 and -20<y<45 and d>6 and ((gx*13+gz*7+y*11)%41<5 or math.sin(gx/7)+math.cos(gz/9)+math.sin(y/5)>2.1):v=0
                        if v==4 and (gx*17+gz*11+y*13)%31==0:v=8+((gx+gz+y)%8)
                        if mode==1 and (x,z) in trees and 0<y-h<=5:v=6
                        if mode==1 and 4<=y-h<=7 and any(abs(x-tx)<=1 and abs(z-tz)<=1 for tx,tz in trees):v=3
                        if mode==4 and abs(cx)>1 and 0<y-h<=6 and 3<=x<=12 and 3<=z<=12:
                            if x in (3,12) or z in (3,12) or y-h==6:v=12 if y-h!=3 else 13
                        ids.append(v)
        metrics['blocks'].update(ids);metrics['sections']+=1;metrics['nonempty']+=any(ids)
        metrics['palettes'][len(set(ids))]+=1
        parts.append(section(ids))
    data=b''.join(parts)
    return struct.pack('>ii',cx,cz)+vi(0)+vi(len(data))+data+b'\0'+light(4,15)

def action_receipt(pid,payload,active):
    """Receipt-only validation of supported normal test actions, never invent a world change."""
    r=BytesIO(payload)
    try:
        kind=read_var(r.read)
        packed=int.from_bytes(r.read(8),'big') if len(payload)>=9 else None
        if packed is None:return None
        def signed(v,bits):return v-(1<<bits) if v&(1<<(bits-1)) else v
        x=signed(packed>>38,26);z=signed((packed>>12)&0x3ffffff,26);y=signed(packed&4095,12)
        if (x//16,z//16) not in active or y not in range(-64,320):return None
        if pid==41:
            d=r.read(1)
            if kind not in (0,2,3) or len(d)!=1 or d[0]>5:return None
        elif pid==66:
            face=read_var(r.read);xyz=r.read(12);flags=r.read(2)
            if kind>1 or face>5 or len(xyz)!=12 or len(flags)!=2 or any(v>1 for v in flags):return None
            if any(not math.isfinite(v) or not 0<=v<=1 for v in struct.unpack('>fff',xyz)):return None
        else:return None
        seq=read_var(r.read)
        if seq>0x7fffffff or r.read(1):return None
        return seq
    except (IndexError,ValueError,RuntimeError):return None

def run_terrain(c,threshold,join,radius,duration,delay_ms,jitter_ms,burst,metrics,duplicates=False):
    active=set(); acked=set(); pending_ack=[]; center=(0,0); yaw=0.; ack_pending=False; sequence=0
    start=time.monotonic();last_move=start;last_tick=start;next_send=start
    ready=False;confirmed=False;loaded=False;movement=0;acks=0;unloads=0;report_at=30
    expected=(2*radius+1)**2; samples=0;full_samples=0;loaded_sum=0;min_loaded=expected;max_loaded=0;near_full_samples=0;first_full=None
    def desired():
        cx,cz=center
        return {(x,z) for z in range(cz-radius,cz+radius+1) for x in range(cx-radius,cx+radius+1)}
    pos=lambda x,y,z:((x&0x3ffffff)<<38)|((z&0x3ffffff)<<12)|(y&0xfff)
    def send(pid,p=b''):
        raw=frame(pid,p,threshold);c.sendall(raw);metrics['tx_bytes']+=len(raw);metrics['tx_packets']+=1
    def load(cols):
        nonlocal ack_pending,pending_ack
        if not cols:return
        send(13)
        for x,z in cols:send(47,column(x,z,metrics));active.add((x,z))
        send(12,vi(len(cols)));ack_pending=True;pending_ack=list(cols);metrics['peak_columns']=max(metrics['peak_columns'],len(active))
    send(51,join)
    # Spawn column and neighbors precede teleport; rest nearest-first after ready.
    load([(0,0)]+([(0,0)] if duplicates else [])+[(-1,0),(0,-1),(0,1),(1,0)])
    send(74,vi(42)+struct.pack('>ddddddffi',8.,64.,8.,0.,0.,0.,0.,10.,0))
    c.settimeout(4)
    while True:
        now=time.monotonic()
        if ready and now-start>=duration:break
        if ready and now-start>=report_at:
            print("terrain progress elapsed=%.3f movement=%d acks=%d active=%d acked_in_view=%d/%d unloads=%d wire_tx=%d"%(now-start,movement,acks,len(active),len(acked&desired()),expected,unloads,metrics["tx_bytes"]),flush=True);report_at+=30
        if now-last_move>20:raise RuntimeError('client movement/ready deadline exceeded')
        if select.select([c],[],[],.01)[0]:
            pid,payload=read_packet(c,threshold);metrics['rx_packets']+=1;metrics['rx_payload_bytes']+=len(payload)
            if pid==0:confirmed|=payload==vi(42)+struct.pack('>dddff',8.,64.,8.,0.,10.)
            elif pid==44:loaded|=payload==b''
            elif pid==11 and len(payload)==4:
                rate=struct.unpack('>f',payload)[0]
                if not math.isfinite(rate) or rate<=0:raise RuntimeError('invalid batch ACK')
                if not ack_pending:raise RuntimeError("unexpected batch ACK")
                acked.update(pending_ack)
                if rate<4.:next_send=max(next_send,now+len(pending_ack)/(20*max(.25,rate)))
                metrics["min_batch_rate"]=min(metrics.get("min_batch_rate",4.),rate)
                pending_ack=[];ack_pending=False;acks+=1
            elif pid==31 and len(payload)==33:
                x,y,z,yaw,pitch,flags=struct.unpack('>dddffB',payload)
                if not all(math.isfinite(v) for v in (x,y,z,yaw,pitch)) or abs(x)>30000000 or abs(z)>30000000 or flags>3:raise RuntimeError('invalid movement')
                center=(math.floor(x/16),math.floor(z/16));movement+=1;last_move=now
            elif pid==13:
                if payload:raise RuntimeError('invalid tick-end')
                metrics['tick_end_receipts']=metrics.get('tick_end_receipts',0)+1
            elif pid==28:metrics['keepalive_receipts']+=1
            elif ready and pid in (41,66):
                seq=action_receipt(pid,payload,active)
                if seq is not None:send(5,vi(seq));metrics['action_receipts']+=1
        if not ready and confirmed and loaded and movement:
            ready=True;start=time.monotonic();last_tick=start;next_send=start
            send(1,vi(9)+b'\0'*16+vi(7)+struct.pack('>ddd',5.,64.,6.)+b'\0\0\0\0'+vi(0))
            send(108,vi(2));send(19,vi(0)+vi(4)+vi(2)+vi(3)+vi(7)+b'\0\0'+b'\0\0')
            print('terrain ready: teleport, loaded and first movement',flush=True)
        if not ready:continue
        now=time.monotonic()
        if now>=next_send and not ack_pending:
            cx,cz=center
            wanted=desired()
            for x,z in sorted(active-wanted):
                send(39,struct.pack('>ii',z,x));active.remove((x,z));acked.discard((x,z));unloads+=1
            angle=math.radians(yaw);fx,fz=-math.sin(angle),math.cos(angle)
            pending=sorted(wanted-active,key=lambda q:(max(abs(q[0]-cx),abs(q[1]-cz)), -round((q[0]-cx)*fx+(q[1]-cz)*fz,6),abs(q[0]-cx)+abs(q[1]-cz),q))
            load(pending[:burst if sequence%5==0 else 1])
            sequence+=1
            next_send=now+max(.015,(delay_ms+(jitter_ms if sequence%2 else -jitter_ms))/1000)
        if now-last_tick>=1:
            last_tick=now
            actual=len(acked&desired());samples+=1;loaded_sum+=actual;min_loaded=min(min_loaded,actual);max_loaded=max(max_loaded,actual)
            if actual==expected:
                full_samples+=1
                if first_full is None:first_full=now-start
            cx,cz=center
            near_full_samples+=all((x,z) in acked for z in range(cz-1,cz+2) for x in range(cx-1,cx+2))
            bx=cx*16+2;bz=cz*16+3
            if center in active:
                block=struct.pack('>Q',pos(bx,64,bz))+vi(7 if sequence%2 else 4)
                send(9,block)
                if duplicates:send(9,block)
                send(50,vi(cx&0xffffffff)+vi(cz&0xffffffff)+light(4,10+sequence%6));metrics['light_updates']+=1
            send(55,vi(9)+vi(1)+struct.pack('>hhh',128 if sequence%2 else -128,0,0))
            send(21,vi(0)+vi(5)+struct.pack('>h',1)+vi(1)+vi(4)+b'\0\0')
            send(46,struct.pack('>q',sequence))
    metrics.update(complete=True,elapsed=time.monotonic()-start,movements=movement,acks=acks,unloads=unloads,retained_columns=len(active),radius=radius,expected_columns=expected,expected_sections=expected*24,final_acked_in_view=len(acked&desired()),final_sent_in_view=len(active&desired()),final_outside=len(acked-desired()),center=list(center),coverage_samples=samples,full_coverage_samples=full_samples,near_full_samples=near_full_samples,min_acked_columns=min_loaded if samples else 0,max_acked_columns=max_loaded,mean_acked_columns=loaded_sum/samples if samples else 0,first_full_seconds=first_full)
    # On a completed bounded fixture, send FIN and drain final client packets
    # briefly. Closing a TCP socket with unread data can produce RST instead
    # of EOF even though the full requested duration succeeded.
    drained=0;deadline=time.monotonic()+1.
    try:
        c.shutdown(socket.SHUT_WR);c.settimeout(.1)
        while time.monotonic()<deadline:
            try:
                tail=c.recv(4096)
                if not tail:break
                drained+=len(tail)
            except socket.timeout:continue
    except OSError:pass # completion measured above, prior failures remain failures
    metrics['shutdown_drained_bytes']=drained
    print(json.dumps(metrics,sort_keys=True),flush=True)

def main():
    a=argparse.ArgumentParser();a.add_argument('--bind',default='127.0.0.1');a.add_argument('--port',type=int,default=25565)
    a.add_argument('--radius',type=int,choices=(2,4,6,8),default=6);a.add_argument('--duration',type=int,default=600)
    a.add_argument('--delay-ms',type=int,default=50);a.add_argument('--jitter-ms',type=int,default=15);a.add_argument('--burst',type=int,default=4)
    a.add_argument('--host-client');a.add_argument('--duplicates',action='store_true',help='loopback regression only: resend identical column/blocks');args=a.parse_args();address=ipaddress.IPv4Address(args.bind)
    assert any(address in ipaddress.IPv4Network(n) for n in ('127.0.0.0/8','10.0.0.0/8','172.16.0.0/12','192.168.0.0/16'))
    assert 5<=args.duration<=600 and 15<=args.delay_ms<=500 and 0<=args.jitter_ms<args.delay_ms and 1<=args.burst<=4
    metrics=dict(blocks=Counter(),palettes=Counter(),sections=0,nonempty=0,tx_bytes=0,tx_packets=0,rx_packets=0,rx_payload_bytes=0,peak_columns=0,light_updates=0,keepalive_receipts=0,action_receipts=0)
    assert not args.duplicates or (args.host_client and address.is_loopback)
    errors=[]
    with socket.socket() as sock:
        sock.bind((str(address),0 if args.host_client else args.port));sock.listen(1);sock.settimeout(30)
        port=sock.getsockname()[1];print('Synthetic terrain fixture port='+str(port),flush=True)
        def run():
            try:fixture(sock,terrain=lambda c,t,j:run_terrain(c,t,j,args.radius,args.duration,args.delay_ms,args.jitter_ms,args.burst,metrics,args.duplicates),terrain_radius=args.radius)
            except Exception as e:
                metrics.update(complete=False,error=str(e));print(json.dumps(metrics,sort_keys=True),flush=True);errors.append(e)
        if args.host_client:
            assert address.is_loopback
            t=threading.Thread(target=run,daemon=True);t.start()
            proc=subprocess.run([args.host_client,str(port),str(args.radius),str(args.duration)]+(["duplicates"] if args.duplicates else []),timeout=args.duration+45)
            t.join(5);assert proc.returncode==0 and not t.is_alive()
        else:run()
    if errors:raise errors[0]
if __name__=='__main__':main()
