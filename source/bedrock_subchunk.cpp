#include "bedrock_subchunk.hpp"
namespace mc {
namespace {
struct Reader {
    const uint8_t* p;
    size_t left;
    bool byte(uint8_t& v){if(!left)return false;v=*p++;--left;return true;}
    bool word(uint32_t& v){
        if(left<4)return false;
        v=uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24);
        p+=4;left-=4;return true;
    }
    bool zigzag_bits(uint32_t& v){
        uint32_t u=0;
        for(unsigned n=0;n<5;++n){
            uint8_t b=0;if(!byte(b)||(n==4&&(b&0xf0)))return false;
            u|=uint32_t(b&127)<<(n*7);
            if(!(b&128)){
                if(n&&!(b&127))return false;
                v=(u>>1)^(0u-(u&1));return true;
            }
        }
        return false;
    }
};
}
bool decode_bedrock_subchunk_v9(const uint8_t* data,size_t n,int32_t expected_y,BedrockDecodedSubchunk& out){
    if(!data||n<5||n>bedrock_subchunk_max_payload||expected_y< -128||expected_y>127)return false;
    Reader r{data,n};
    uint8_t version=0,layers=0,y=0,header=0;
    if(!r.byte(version)||version!=9||!r.byte(layers)||layers!=1||!r.byte(y)||
       (y<128?int32_t(y):int32_t(y)-256)!=expected_y||!r.byte(header)||!(header&1))return false;
    const unsigned bits=header>>1;
    BedrockDecodedSubchunk next;
    next.indices.resize(SECTION_VOLUME);
    if(!bits){
        uint32_t id=0;if(!r.zigzag_bits(id)||r.left)return false;
        next.palette.push_back(id);
    }else{
        if(bits>6&&bits!=8&&bits!=16)return false;
        const unsigned per=32u/bits;
        const uint32_t mask=(1u<<bits)-1;
        size_t index=0;
        while(index<SECTION_VOLUME){
            uint32_t word=0;if(!r.word(word))return false;
            for(unsigned slot=0;slot<per&&index<SECTION_VOLUME;++slot)
                next.indices[index++]=static_cast<uint16_t>((word>>(slot*bits))&mask);
        }
        uint32_t count=0;if(!r.zigzag_bits(count)||!count||count>SECTION_VOLUME||count>(1u<<bits)||count>r.left)return false;
        next.palette.resize(count);
        for(auto& id:next.palette)if(!r.zigzag_bits(id))return false;
        if(r.left)return false;
        for(auto i:next.indices)if(i>=count)return false;
    }
    out=std::move(next);return true;
}
bool apply_bedrock_subchunk_v9(World& world,const BedrockWorldAdapter& adapter,uint64_t session,SectionPos pos,const uint8_t* bytes,size_t size){
    if(!session||session!=adapter.session()||!World::valid_position(pos))return false;
    BedrockDecodedSubchunk sub;
    if(!decode_bedrock_subchunk_v9(bytes,size,pos.y,sub))return false;
    return adapter.put_section(world,session,pos,DecodedOrder::xyz_y_fastest,1,
                               sub.palette.data(),sub.palette.size(),sub.indices.data(),sub.indices.size());
}
}
