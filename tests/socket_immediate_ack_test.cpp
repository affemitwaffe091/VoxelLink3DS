// Controlled neutral TCP fixture; listens only on ephemeral IPv4 loopback.
#include "mc_protocol.hpp"
#include <cassert>
#include <cstdio>
#include <poll.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
using namespace mc;
namespace {
Bytes read_n(int fd,size_t n){Bytes out;while(out.size()<n){pollfd p{fd,POLLIN,0};if(poll(&p,1,300)!=1||!(p.revents&POLLIN))return {};uint8_t b[256];auto k=recv(fd,b,std::min(sizeof b,n-out.size()),0);if(k<=0)return {};out.insert(out.end(),b,b+k);}return out;}
void send_all(int fd,const Bytes& b){size_t off=0;while(off<b.size()){auto n=send(fd,b.data()+off,b.size()-off,0);assert(n>0);off+=size_t(n);}}
}
int main(){
 int listener=socket(AF_INET,SOCK_STREAM,0);assert(listener>=0);sockaddr_in a{};a.sin_family=AF_INET;a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);assert(bind(listener,reinterpret_cast<sockaddr*>(&a),sizeof(a))==0&&listen(listener,1)==0);socklen_t n=sizeof(a);assert(getsockname(listener,reinterpret_cast<sockaddr*>(&a),&n)==0);
 const uint16_t port=ntohs(a.sin_port);std::array<uint8_t,16> id{};Protocol p;SocketSession socket;
 assert(p.begin_local_login("127.0.0.1",port,"NeutralFixture",id)&&socket.connect_local(port));int peer=accept(listener,nullptr,nullptr);assert(peer>=0);
 assert(socket.pump(p));assert(socket.sent_bytes()>0);assert(read_n(peer,socket.sent_bytes()).size()==socket.sent_bytes());
 size_t sent=socket.sent_bytes();Bytes login(id.begin(),id.end());assert(put_string(login,"NeutralFixture",16));put_var(login,0);login.insert(login.end(),16,0);login.push_back(0);auto b=frame(2,login);send_all(peer,Bytes(b.begin(),b.begin()+2));assert(socket.pump(p)&&p.state()==State::login&&socket.sent_bytes()==sent);
 send_all(peer,Bytes(b.begin()+2,b.end()));assert(socket.pump(p)&&p.state()==State::config);
 // No next application/UI frame: receive the reply now. The old implementation
 // returns with ACK and hello still queued in Protocol.tx_.
 if(socket.sent_bytes()==sent){std::puts("FAIL: login/config reply deferred to another pump");socket.close();close(peer);close(listener);return 3;}
 auto out=read_n(peer,socket.sent_bytes()-sent);size_t pos=0;uint32_t packet=0;Bytes body;
 for(auto expected:{3u,0u,2u,2u}){assert(take_frame(out,pos,packet,body)==Read::ok&&packet==expected);}
 assert(pos==out.size());
 sent=socket.sent_bytes();send_all(peer,frame(3,{}));assert(socket.pump(p)&&p.state()==State::play&&!p.dimension_joined());
 auto response=read_n(peer,2);assert(response==frame(3,{})&&socket.sent_bytes()==sent+response.size());
 assert(socket.queued_send_bytes()==0);
 Bytes keep{0,1,2,3,4,5,6,7};send_all(peer,frame(46,keep));
 assert(socket.pump(p));assert(read_n(peer,frame(28,keep).size())==frame(28,keep));
 // Two valid-size local fixture opaque payloads pressure the kernel send
 // queue without a reading peer. Verify byte order and no inbound consumption
 // while a partial send remains. This is not a real server workload.
 int receive_buffer=65536;assert(setsockopt(peer,SOL_SOCKET,SO_RCVBUF,&receive_buffer,sizeof(receive_buffer))==0);
 Bytes large(1800000,0x55),large2(1800000,0x66);
 assert(p.send_play_packet(22,large)&&p.send_play_packet(22,large2));
 Bytes expected=frame(22,large),second=frame(22,large2);expected.insert(expected.end(),second.begin(),second.end());
 assert(socket.pump(p));
 const size_t partial=socket.queued_send_bytes();bool blocked_read=false;
 if(partial){
    send_all(peer,frame(46,keep));
    size_t before=socket.received_bytes();assert(socket.pump(p));
    if(socket.queued_send_bytes()){assert(socket.received_bytes()==before);blocked_read=true;}
    expected.insert(expected.end(),{9,28,0,1,2,3,4,5,6,7});
 }else{send_all(peer,frame(46,keep));expected.insert(expected.end(),{9,28,0,1,2,3,4,5,6,7});}
 size_t consumed=0;
 for(unsigned i=0;i<10000&&consumed<expected.size();++i){
    pollfd ready{peer,POLLIN,0};int nready=poll(&ready,1,20);assert(nready>=0);
    if(nready){uint8_t data[65536];auto k=recv(peer,data,sizeof(data),0);assert(k>0&&size_t(k)<=expected.size()-consumed&&std::equal(data,data+k,expected.begin()+consumed));consumed+=size_t(k);}
    assert(socket.pump(p));
 }
 assert(consumed==expected.size());std::printf("exact ordered bytes=%zu first pending=%zu inbound deferred=%d\n",consumed,partial,int(blocked_read));
 assert(socket.queued_send_bytes()==0);socket.close();close(peer);close(listener);std::puts("ordinary localhost socket exact immediate login/config and finish ACK, no false Join PASS");
}
