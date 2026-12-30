#include "bedrock_packets.hpp"
#include <cstring>
#include <cmath>
#include <zlib.h>
namespace mc {
namespace {
struct Reader {
 const uint8_t* p;size_t left;
 bool byte(uint8_t& b){if(!left)return false;b=*p++;--left;return true;}
 bool uvar(uint64_t& v,unsigned bits){
    v=0;unsigned max=(bits+6)/7;
    for(unsigned i=0;i<max;++i){
        uint8_t b=0;if(!byte(b))return false;
        if(i==max-1&&uint32_t(b)>=(1u<<(bits-7*i)))return false;
        v|=uint64_t(b&127)<<(7*i);
        if(!(b&128))return !i||(b&127);
    }
    return false;
 }
 bool u32(uint32_t& v){uint64_t n=0;if(!uvar(n,32))return false;v=uint32_t(n);return true;}
 bool signed32(int32_t& v){uint32_t u=0;if(!u32(u))return false;
    int64_t n=(u&1)?-int64_t(u/2)-1:int64_t(u/2);v=int32_t(n);return true;}
 bool float32(float& v){
    if(left<4)return false;
    uint32_t bits=uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);
    p+=4;left-=4;std::memcpy(&v,&bits,4);return std::isfinite(v);
 }
};
bool body(const BedrockBatch& batch,size_t index,uint16_t id,Reader& r){
    if(index>=batch.frames.size())return false;
    const auto& f=batch.frames[index];
    if(f.id!=id||f.sender||f.target||f.offset>batch.bytes.size()||f.size>batch.bytes.size()-f.offset||!f.size)return false;
    r={batch.bytes.data()+f.offset,f.size};return true;
}
}
bool decode_bedrock_batch(const uint8_t* data,size_t n,BedrockBatch& out){
    if(!data||n<2||n>bedrock_batch_cap+1)return false;
    BedrockBatch next;
    if(data[0]==255)next.bytes.assign(data+1,data+n);
    else if(data[0]==0){
        next.bytes.resize(bedrock_batch_cap);
        z_stream z{};
        if(inflateInit2(&z,-MAX_WBITS)!=Z_OK)return false;
        z.next_in=const_cast<Bytef*>(data+1);z.avail_in=static_cast<uInt>(n-1);
        z.next_out=next.bytes.data();z.avail_out=static_cast<uInt>(next.bytes.size());
        const int result=inflate(&z,Z_FINISH);
        bool ok=result==Z_STREAM_END&&!z.avail_in&&z.total_out>0;
        size_t used=z.total_out;inflateEnd(&z);
        if(!ok)return false;
        next.bytes.resize(used);
    }else return false;
    Reader r{next.bytes.data(),next.bytes.size()};
    while(r.left){
        uint32_t len=0;
        if(next.frames.size()>=bedrock_frame_count||!r.u32(len)||!len||len>bedrock_frame_cap||len>r.left)return false;
        Reader frame{r.p,len};
        r.p+=len;r.left-=len;
        uint32_t header=0;if(!frame.u32(header)||header>0x3fff)return false;
        next.frames.push_back({uint16_t(header&1023),uint8_t((header>>10)&3),uint8_t((header>>12)&3),
            size_t(frame.p-next.bytes.data()),frame.left});
    }
    if(next.frames.empty())return false;
    out=std::move(next);return true;
}
bool decode_bedrock_update(const BedrockBatch& batch,size_t index,BedrockBlockUpdate& out){
    Reader r{};BedrockBlockUpdate next;
    if(!body(batch,index,21,r)||!r.signed32(next.x)||!r.signed32(next.y)||!r.signed32(next.z)||
       !r.u32(next.runtime)||!r.u32(next.flags)||!r.u32(next.layer)||r.left)return false;
    out=next;return true;
}
bool apply_bedrock_update(World& world,const BedrockWorldAdapter& registry,uint64_t session,const BedrockBlockUpdate& u){
    // Only ordinary network update, single layer, existing loaded sections.
    // Unknown flag semantics are not interpreted and do not mutate geometry.
    return u.flags==2&&u.layer==0&&world.has_section(section_position(u.x,u.y,u.z))&&
        registry.update(world,session,u.x,u.y,u.z,u.runtime,u.layer);
}
bool decode_bedrock_actor_move(const BedrockBatch& batch,size_t index,BedrockActorMove& out){
    Reader r{};BedrockActorMove next;
    if(!body(batch,index,18,r)||!r.uvar(next.runtime,64)||!r.byte(next.flags))return false;
    for(float& f:next.position)if(!r.float32(f))return false;
    for(uint8_t& b:next.raw_rotation)if(!r.byte(b))return false;
    if(r.left)return false;
    out=next;return true;
}
}
