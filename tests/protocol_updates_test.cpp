#include "mc_protocol.hpp"
#include <cassert>
#include <cstdio>
#include <limits>
using namespace mc;
static void be(Bytes& b,uint64_t v,unsigned n){while(n)b.push_back(uint8_t(v>>(8*--n)));}
static void packet(Protocol&p,uint32_t id,const Bytes& b){auto a=frame(id,b);assert(p.feed(a.data(),a.size()));}
static Bytes spawninfo(){Bytes b;put_var(b,0);put_string(b,"fixture:world",512);b.insert(b.end(),{0,0,0,0,0,63});return b;}
static void setup(Protocol& p){
    std::array<uint8_t,16> uuid{};uuid[15]=1;assert(p.begin_local_login("127.0.0.1",12345,"VoxelFixture",uuid));p.take_outbound();
    Bytes b(uuid.begin(),uuid.end());put_string(b,"VoxelFixture",16);b.push_back(0);b.insert(b.end(),17,0);packet(p,2,b);
    b.clear();put_string(b,"minecraft:dimension_type",512);put_var(b,1);put_string(b,"fixture:dimension",512);b.insert(b.end(),{1,10});
    b.insert(b.end(),{3,0,5,'m','i','n','_','y'});be(b,uint32_t(-16),4);b.insert(b.end(),{3,0,6,'h','e','i','g','h','t'});be(b,32,4);b.push_back(0);packet(p,7,b);
    packet(p,3,{});
    b.clear();be(b,1,4);b.push_back(0);put_var(b,1);put_string(b,"fixture:world",512);b.insert(b.end(),{1,4,4,0,1,0});auto spawn=spawninfo();b.insert(b.end(),spawn.begin(),spawn.end());b.insert(b.end(),{0,0});packet(p,51,b);p.take_outbound();
}
int main(){
    Protocol p;setup(p);
    size_t updates=0,unloads=0,resets=0;
    p.on_forget=[&](int32_t x,int32_t z){assert(x==-2&&z==3);unloads++;};
    p.on_block=[&](int32_t x,int32_t y,int32_t z,uint32_t state){assert(x==-31&&y==-1&&z==49&&state==7);updates++;};
    p.on_world_reset=[&](bool registry){assert(registry==(resets==1));resets++;};
    Bytes b;be(b,((uint64_t(-31)&0x3ffffff)<<38)|((uint64_t(49)&0x3ffffff)<<12)|(uint64_t(-1)&4095),8);put_var(b,7);packet(p,9,b);
    b.clear();be(b,((uint64_t(-2)&0x3fffff)<<42)|(uint64_t(3)<<20)|(uint64_t(-1)&0xfffff),8);put_var(b,1);put_var(b,(7<<12)|(1<<8)|(1<<4)|15);packet(p,87,b);assert(updates==2);
    b.clear();be(b,3,4);be(b,uint32_t(-2),4);packet(p,39,b);assert(unloads==1);
    auto respawn=spawninfo();respawn.push_back(0);packet(p,85,respawn);assert(resets==1);
    packet(p,121,{});assert(resets==2&&p.state()==State::config);p.take_outbound();
    Protocol q;setup(q);q.on_block=[&](int32_t,int32_t,int32_t,uint32_t){assert(false);};
    b.clear();be(b,0,8);put_var(b,2);put_var(b,7<<12);b.push_back(0x80);
    auto malformed=frame(87,b);assert(!q.feed(malformed.data(),malformed.size()));
    Protocol drain;setup(drain);Bytes input;
    for(int i=0;i<20;i++){auto f=frame(46,Bytes(8,0));input.insert(input.end(),f.begin(),f.end());}
    size_t processed=0;assert(drain.feed_bounded(input.data(),input.size(),8,processed)&&processed==8&&drain.pending_receive_bytes()>0);
    assert(drain.feed_bounded(nullptr,0,8,processed)&&processed==8);
    assert(drain.feed_bounded(nullptr,0,8,processed)&&processed==4&&drain.pending_receive_bytes()==0);
    Protocol lit;setup(lit);
    Bytes lighting{0,0,1,1,0,0,0,1};put_var(lighting,2048);
    lighting.insert(lighting.end(),2048,0xff);lighting.push_back(0);
    packet(lit,50,lighting);assert(lit.light_updates()==1);
    Protocol badlight;setup(badlight);
    lighting[3]=16; // dimension 2 sections + 2 boundary layers: bit 4 invalid
    auto bad=frame(50,lighting);assert(!badlight.feed(bad.data(),bad.size())&&badlight.light_updates()==0);
    Protocol rate;setup(rate);rate.take_outbound();
    assert(!rate.set_chunk_batch_rate(0)&&!rate.set_chunk_batch_rate(5)&&!rate.set_chunk_batch_rate(std::numeric_limits<float>::quiet_NaN()));
    assert(rate.set_chunk_batch_rate(.5f));packet(rate,12,Bytes{1});
    assert(rate.take_outbound()==frame(11,Bytes{0x3f,0,0,0}));
    auto with_biome=[](uint8_t bits,bool malformed){
        Bytes sections{0,0,0,0,0,0}; // section counters and singleton air
        sections.push_back(bits);
        if(bits<=8){sections.push_back(1);sections.push_back(1);} // only biome id1
        const size_t words=(4096+64/bits-1)/(64/bits);
        for(size_t i=0;i<words;++i)be(sections,(i==0&&malformed)?1:0,8);
        sections.insert(sections.end(),{0,0,0,0,0,0,0,1}); // second singleton section
        Bytes chunk(8,0);put_var(chunk,0);put_var(chunk,uint32_t(sections.size()));chunk.insert(chunk.end(),sections.begin(),sections.end());
        chunk.insert(chunk.end(),7,0);return chunk;
    };
    for(uint8_t bits:{1,9}){
        Protocol biome;setup(biome);unsigned published=0;biome.on_section=[&](int32_t,int32_t,int32_t,const uint32_t* values,size_t n){assert(n==4096&&values[0]==0);++published;};
        packet(biome,47,with_biome(bits,false));assert(published==2);
    }
    Protocol invalid_biome;setup(invalid_biome);invalid_biome.on_section=[](int32_t,int32_t,int32_t,const uint32_t*,size_t){assert(false);};
    auto wrong=frame(47,with_biome(1,true));assert(!invalid_biome.feed(wrong.data(),wrong.size()));
    std::puts("bounded update/unload/respawn/reconfig and 8+8+4 packet drain PASS");
}
