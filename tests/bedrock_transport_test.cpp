#include "bedrock_transport.hpp"
#include <cassert>
#include <cstring>
#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
using namespace mc;
int main(){
    // Generated UpdateBlock x=-13,y=-5,z=39, runtime=19, flags=2, layer=0.
    const uint8_t body[]={25,9,78,19,2,0};
    BedrockPacketView v{21,0,0,body,sizeof(body)};
    std::vector<uint8_t> encoded;
    assert(encode_bedrock_batch(&v,1,false,encoded));
    const std::vector<uint8_t> oracle={255,7,21,25,9,78,19,2,0};
    assert(encoded==oracle);
    BedrockBatch batch;assert(decode_bedrock_batch(encoded.data(),encoded.size(),batch));
    BedrockBlockUpdate update;assert(decode_bedrock_update(batch,0,update)&&update.x==-13&&update.y==-5&&update.z==39);
    assert(encode_bedrock_batch(&v,1,true,encoded));
    assert(decode_bedrock_batch(encoded.data(),encoded.size(),batch)&&decode_bedrock_update(batch,0,update)&&update.runtime==19);
    auto before=encoded;v.id=1024;
    assert(!encode_bedrock_batch(&v,1,false,encoded)&&encoded==before);v.id=21;
    assert(!encode_bedrock_batch(nullptr,1,false,encoded)&&encoded==before);
    RakLocalFrame tx;tx.payload={0xfe};tx.payload.insert(tx.payload.end(),encoded.begin(),encoded.end());
    std::vector<uint8_t> datagram;assert(encode_rak_local(tx,datagram));
    // Independent wire header golden: seq0, reliable ordered, length BE bits, indices0, channel0.
    assert(datagram.size()==tx.payload.size()+14&&datagram[0]==0x84&&datagram[4]==0x60&&
        ((unsigned(datagram[5])<<8)|datagram[6])==tx.payload.size()*8);
    // Actual loopback UDP only, ephemeral port, no external target or server login.
    int receiver=socket(AF_INET,SOCK_DGRAM,0),sender=socket(AF_INET,SOCK_DGRAM,0);
    assert(receiver>=0&&sender>=0);
    timeval timeout{1,0};assert(!setsockopt(receiver,SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof(timeout)));
    sockaddr_in local{};local.sin_family=AF_INET;local.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    assert(!bind(receiver,reinterpret_cast<sockaddr*>(&local),sizeof(local)));
    socklen_t len=sizeof(local);assert(!getsockname(receiver,reinterpret_cast<sockaddr*>(&local),&len));
    assert(sendto(sender,datagram.data(),datagram.size(),0,reinterpret_cast<sockaddr*>(&local),len)==ssize_t(datagram.size()));
    uint8_t wire[rak_local_datagram_cap+1]={};auto n=recv(receiver,wire,sizeof(wire),0);
    assert(n==ssize_t(datagram.size())&&!std::memcmp(wire,datagram.data(),size_t(n)));
    close(sender);close(receiver);
    RakLocalFrame rx;assert(decode_rak_local(wire,size_t(n),rx)&&rx.payload==tx.payload);
    RakLocalOrder admission;assert(admission.accept(rx)&&!admission.accept(rx));
    rx.datagram=2;rx.reliable=2;rx.order=2;assert(!admission.accept(rx));
    rx.datagram=rx.reliable=rx.order=1;assert(admission.accept(rx));
    assert(rx.payload[0]==0xfe&&decode_bedrock_batch(rx.payload.data()+1,rx.payload.size()-1,batch));
    wire[4]|=0x10;assert(!decode_rak_local(wire,size_t(n),rx));wire[4]=0x60;
    wire[6]|=1;assert(!decode_rak_local(wire,size_t(n),rx));
    assert(!decode_rak_local(datagram.data(),datagram.size()-1,rx));
    std::cout<<"bounded batch serialization + actual loopback UDP encapsulation subset PASS\n";
}
