#include "bedrock_transport.hpp"
#include <zlib.h>
namespace mc {
namespace {
constexpr uint32_t mask24=0xffffff;
size_t width(uint32_t n){size_t k=1;while(n>=128){n>>=7;++k;}return k;}
void var(std::vector<uint8_t>& bytes,uint32_t n){
    while(n>=128){bytes.push_back(uint8_t(n&127)|128);n>>=7;}bytes.push_back(uint8_t(n));
}
uint32_t header(const BedrockPacketView& p){return p.id|(uint32_t(p.sender)<<10)|(uint32_t(p.target)<<12);}
void u24(std::vector<uint8_t>& bytes,uint32_t n){for(unsigned s=0;s<24;s+=8)bytes.push_back(uint8_t(n>>s));}
uint32_t get24(const uint8_t* p){return uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16);}
}
bool encode_bedrock_batch(const BedrockPacketView* p,size_t count,bool compress,std::vector<uint8_t>& out){
    if(!p||!count||count>bedrock_frame_count)return false;
    size_t total=0;
    for(size_t i=0;i<count;++i){
        if(p[i].id>1023||p[i].sender>3||p[i].target>3||p[i].size>bedrock_frame_cap||(!p[i].body&&p[i].size))return false;
        size_t frame=p[i].size+width(header(p[i]));
        if(frame>bedrock_frame_cap)return false;
        size_t charged=frame+width(uint32_t(frame));
        if(charged>bedrock_batch_cap-total)return false;
        total+=charged;
    }
    std::vector<uint8_t> plain;
    plain.reserve(total+(compress?0:1));
    if(!compress)plain.push_back(255);
    for(size_t i=0;i<count;++i){
        auto h=header(p[i]);var(plain,uint32_t(p[i].size+width(h)));var(plain,h);
        if(p[i].size)plain.insert(plain.end(),p[i].body,p[i].body+p[i].size);
    }
    if(!compress){out.swap(plain);return true;}
    std::vector<uint8_t> next(bedrock_batch_cap+1);
    z_stream z{};
    if(deflateInit2(&z,Z_BEST_SPEED,Z_DEFLATED,-MAX_WBITS,8,Z_DEFAULT_STRATEGY)!=Z_OK)return false;
    z.next_in=plain.data();z.avail_in=static_cast<uInt>(plain.size());z.next_out=next.data()+1;z.avail_out=bedrock_batch_cap;
    int result=deflate(&z,Z_FINISH);bool ok=result==Z_STREAM_END&&!z.avail_in;
    size_t used=z.total_out;deflateEnd(&z);
    if(!ok||!used)return false;
    next.resize(used+1);out.swap(next);return true;
}
bool encode_rak_local(const RakLocalFrame& f,std::vector<uint8_t>& out){
    if(f.datagram>mask24||f.reliable>mask24||f.order>mask24||f.channel||
       f.payload.empty()||f.payload.size()>rak_local_datagram_cap-14)return false;
    std::vector<uint8_t> next;next.reserve(f.payload.size()+14);
    next.push_back(0x84);u24(next,f.datagram);next.push_back(0x60);
    auto bits=f.payload.size()*8;next.push_back(uint8_t(bits>>8));next.push_back(uint8_t(bits));
    u24(next,f.reliable);u24(next,f.order);next.push_back(f.channel);
    next.insert(next.end(),f.payload.begin(),f.payload.end());out.swap(next);return true;
}
bool decode_rak_local(const uint8_t* p,size_t n,RakLocalFrame& out){
    if(!p||n<15||n>rak_local_datagram_cap||p[0]!=0x84||p[4]!=0x60||p[13]!=0)return false;
    unsigned bits=(unsigned(p[5])<<8)|p[6];
    if(!bits||(bits%8)||bits/8!=n-14)return false;
    RakLocalFrame next;next.datagram=get24(p+1);next.reliable=get24(p+7);next.order=get24(p+10);
    next.payload.assign(p+14,p+n);out=std::move(next);return true;
}
bool RakLocalOrder::accept(const RakLocalFrame& f){
    if(f.channel||f.payload.empty()||f.payload.size()>rak_local_datagram_cap-14||
       f.datagram!=datagram_||f.reliable!=reliable_||f.order!=order_)return false;
    datagram_=(datagram_+1)&mask24;reliable_=(reliable_+1)&mask24;order_=(order_+1)&mask24;return true;
}
}
