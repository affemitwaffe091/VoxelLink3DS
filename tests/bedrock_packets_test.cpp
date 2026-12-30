#include "bedrock_packets.hpp"
#include "bedrock_actors.hpp"
#include "bedrock_subchunk.hpp"
#include <cassert>
#include <cstring>
#include <iostream>
#include <zlib.h>
using namespace mc;
static void var(std::vector<uint8_t>& v,uint64_t u){while(u>=128){v.push_back(uint8_t(u&127)|128);u>>=7;}v.push_back(uint8_t(u));}
static void zig(std::vector<uint8_t>& v,int32_t s){uint32_t x=uint32_t(s);var(v,(x<<1)^(0u-(x>>31)));}
static void f32(std::vector<uint8_t>& v,float value){uint32_t n=0;std::memcpy(&n,&value,4);for(int k=0;k<4;++k)v.push_back(uint8_t(n>>(8*k)));}
static void frame(std::vector<uint8_t>& out,const std::vector<uint8_t>& bytes){var(out,bytes.size());out.insert(out.end(),bytes.begin(),bytes.end());}
static std::vector<uint8_t> compressed(const std::vector<uint8_t>& plain){
    std::vector<uint8_t> v(compressBound(plain.size())+1);
    z_stream z{};assert(deflateInit2(&z,Z_BEST_SPEED,Z_DEFLATED,-MAX_WBITS,8,Z_DEFAULT_STRATEGY)==Z_OK);
    z.next_in=const_cast<Bytef*>(plain.data());z.avail_in=plain.size();z.next_out=v.data()+1;z.avail_out=v.size()-1;
    assert(deflate(&z,Z_FINISH)==Z_STREAM_END);v.resize(z.total_out+1);assert(deflateEnd(&z)==Z_OK);return v;
}
int main(){
    std::vector<uint8_t> update;var(update,21);zig(update,-13);zig(update,-5);zig(update,39);var(update,0xfedcba98u);var(update,2);var(update,0);
    std::vector<uint8_t> move;var(move,18);var(move,0xfedcba9800000007ull);move.push_back(0);f32(move,1.5f);f32(move,-2.5f);f32(move,3.5f);move.insert(move.end(),{10,20,30});
    std::vector<uint8_t> plain;frame(plain,update);frame(plain,move);
    auto packed=compressed(plain);
    std::vector<uint8_t> raw={255};raw.insert(raw.end(),plain.begin(),plain.end());
    BedrockWorldAdapter registry;BedrockStateMap entries[]={{19,0},{0xfedcba98u,5}};
    assert(registry.configure(bedrock_research_protocol,5,entries,2));
    World world;std::vector<BlockState> empty(4096);
    assert(world.put_section({-1,-1,2},empty.data()));
    for(auto* v:{&packed,&raw}){
        BedrockBatch batch;assert(decode_bedrock_batch(v->data(),v->size(),batch)&&batch.frames.size()==2);
        BedrockBlockUpdate change;assert(decode_bedrock_update(batch,0,change)&&change.runtime==0xfedcba98u);
        assert(apply_bedrock_update(world,registry,5,change)&&world.block(-13,-5,39)==5);
        assert(!apply_bedrock_update(world,registry,4,change));change.layer=1;assert(!apply_bedrock_update(world,registry,5,change));
        BedrockActorMove actor;assert(decode_bedrock_actor_move(batch,1,actor)&&actor.runtime==0xfedcba9800000007ull);
        assert(actor.position[1]==-2.5f&&actor.raw_rotation[0]==10&&actor.raw_rotation[2]==30);
        assert(!decode_bedrock_update(batch,1,change));
        auto before=batch.frames.size();assert(!decode_bedrock_batch(v->data(),v->size()-1,batch)&&batch.frames.size()==before);
    }
    BedrockBatch batch;packed.push_back(0);assert(!decode_bedrock_batch(packed.data(),packed.size(),batch));
    auto huge=compressed(std::vector<uint8_t>(bedrock_batch_cap+1,0));assert(!decode_bedrock_batch(huge.data(),huge.size(),batch));
    std::vector<uint8_t> too_many={255};for(size_t i=0;i<=bedrock_frame_count;++i)frame(too_many,update);
    assert(!decode_bedrock_batch(too_many.data(),too_many.size(),batch));
    const uint8_t bad[]={255,1,0x80};assert(!decode_bedrock_batch(bad,sizeof(bad),batch));
    const uint8_t unknown_compressor[]={1,1,1};assert(!decode_bedrock_batch(unknown_compressor,sizeof(unknown_compressor),batch));
    const uint8_t reserved_header[]={255,3,128,128,1};assert(!decode_bedrock_batch(reserved_header,sizeof(reserved_header),batch));
    const uint8_t overlong_size[]={255,129,0,21};assert(!decode_bedrock_batch(overlong_size,sizeof(overlong_size),batch));
    std::vector<uint8_t> split={255};std::vector<uint8_t> subclient;
    var(subclient,21|(1u<<10));subclient.insert(subclient.end(),update.begin()+1,update.end());frame(split,subclient);
    assert(decode_bedrock_batch(split.data(),split.size(),batch)&&batch.frames[0].sender==1);
    BedrockBlockUpdate blocked;
    assert(!decode_bedrock_update(batch,0,blocked));
    std::cout<<"bounded raw/deflate batch -> current block update and raw actor move fixture PASS\n";
}
