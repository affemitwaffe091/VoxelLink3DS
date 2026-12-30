#include "mc_protocol.hpp"
#include <cassert>
#include <cstdio>
#include <limits>
#include <fstream>
#include <iterator>
using namespace mc;
static void be(Bytes& b,uint64_t v,unsigned n){while(n)b.push_back(uint8_t(v>>(8*--n)));}
static void packet(Protocol&p,uint32_t id,const Bytes& b){auto a=frame(id,b);assert(p.feed(a.data(),a.size()));}
static Bytes spawninfo(){Bytes b;put_var(b,0);put_string(b,"fixture:world",512);b.insert(b.end(),{0,0,0,0,0,63});return b;}
static void setup(Protocol& p){
    std::array<uint8_t,16> uuid{};uuid[15]=1;assert(p.begin_local_login("127.0.0.1",12345,"VoxelFixture",uuid));p.take_outbound();
    Bytes b(uuid.begin(),uuid.end());put_string(b,"VoxelFixture",16);b.push_back(0);b.insert(b.end(),17,0);packet(p,2,b);
    b.clear();put_string(b,"minecraft:dimension_type",512);put_var(b,1);put_string(b,"fixture:dimension",512);b.insert(b.end(),{1,10});
    b.insert(b.end(),{3,0,5,'m','i','n','_','y'});be(b,uint32_t(-64),4);b.insert(b.end(),{3,0,6,'h','e','i','g','h','t'});be(b,384,4);b.push_back(0);packet(p,7,b);
    packet(p,3,{});
    b.clear();be(b,1,4);b.push_back(0);put_var(b,1);put_string(b,"fixture:world",512);b.insert(b.end(),{1,4,4,0,1,0});auto spawn=spawninfo();b.insert(b.end(),spawn.begin(),spawn.end());b.insert(b.end(),{0,0});packet(p,51,b);p.take_outbound();
}
int main(int argc,char** argv){
    Protocol p;setup(p);
    WorldLighting lighting; unsigned light_calls=0;
    p.on_light=[&](int32_t x,int32_t z,int32_t base,const std::vector<SectionLightPatch>& patch){
        assert(x==0&&z==0&&base==-5&&patch.size()==26);
        assert(patch[11].sky.kind==LightKind::data&&patch[11].block.kind==LightKind::data);
        assert(patch[12].sky.kind==LightKind::zero&&patch[10].block.kind==LightKind::zero);
        assert(patch[11].sky.bytes.size()==2048&&patch[11].block.bytes.size()==2048);
        std::vector<SectionPos> changed;
        assert(lighting.apply_column(x,z,base,patch,changed));
        assert(changed.size()==3);++light_calls;
    };
    Bytes light;
    if(argc==2){
        std::ifstream in(argv[1],std::ios::binary);
        light.assign(std::istreambuf_iterator<char>(in),{});
        assert(light.size()==4116);
    }else{
        light={0,0,2,0,8,2,0,8,2,0,16,2,0,4,1};
        put_var(light,2048);light.insert(light.end(),2048,0xff);
        light.push_back(1);put_var(light,2048);light.insert(light.end(),2048,0xee);
    }
    packet(p,50,light);
    assert(light_calls==1&&p.light_updates()==1);
    auto pos=section_position(0,102,2);assert(pos.x==0&&pos.y==6&&pos.z==0);
    auto shot=lighting.snapshot(pos);assert(shot.valid());
    const uint16_t cell=shot.cells[((6+1)*18+2+1)*18+1];
    assert(cell==uint16_t(768|15|(14<<4)));
    assert(lighting.sample(0,102,2)==cell&&lighting.sample(0,86,2)==512&&lighting.sample(0,118,2)==256);
    assert(lighting.sample(16,102,2)==0);
    std::printf("779 light oracle: section base=-5 target y=6 index=11 sky=%u block=%u known=%u PASS\n",unsigned(cell&15),unsigned((cell>>4)&15),unsigned(cell>>8));
}
