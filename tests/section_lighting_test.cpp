#include "section_lighting.hpp"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace mc;
int main(){
    WorldLighting light;
    std::vector<SectionPos> changed;
    std::vector<SectionLightPatch> p(3);
    p[1].sky={LightKind::zero,{}};p[1].block={LightKind::data,std::vector<uint8_t>(2048,0)};
    // local x=1,y=4,z=3 (odd index), low neighbor x=0
    size_t i=section_index(1,4,3);
    p[1].block.bytes[i/2]=0xf0;
    assert(light.apply_column(-2,3,-2,p,changed)&&changed.size()==1&&changed[0].y==-1);
    auto snap=light.snapshot({-2,-1,3});
    assert(snap.valid());
    assert(face_light(snap,0,4,3,0,1)==1.f);
    assert(std::fabs(face_light(snap,1,4,3,0,-1)-.1f)<.001f);
    assert(face_light(snap,15,4,3,0,1)==1.f); // unknown neighbor
    auto bytes=light.bytes();assert(light.apply_column(-2,3,-2,p,changed)&&changed.empty()&&light.bytes()==bytes);
    p[1].block={LightKind::zero,{}};p[1].sky={};
    assert(light.apply_column(-2,3,-2,p,changed)&&changed.size()==1&&light.bytes()<bytes);
    assert(face_light(snap,0,4,3,0,1)==1.f); // immutable prior snapshot
    auto next=light.snapshot({-2,-1,3});assert(std::fabs(face_light(next,0,4,3,0,1)-.1f)<.001f);
    p[1].sky={LightKind::data,std::vector<uint8_t>(2048,0xff)};p[1].block={LightKind::zero,{}};
    assert(light.apply_column(-1,3,-2,p,changed));next=light.snapshot({-2,-1,3});
    assert(face_light(next,15,4,3,0,1)==1.f); // actual border sky
    std::vector<uint32_t> raw(biome_cells);for(size_t n=0;n<raw.size();++n)raw[n]=uint32_t(n+100);
    SectionBiomes biome;assert(biome.assign(raw.data(),raw.size()));
    bool different=false;uint32_t id=0;
    assert(light.set_biomes({-2,-1,3},biome,different)&&different);
    assert(light.biome({-2,-1,3},8,4,12,id)&&id==section_index(8,4,12)+100);
    assert(!light.biome({-2,-1,3},16,0,0,id));
    assert(light.set_biomes({-2,-1,3},biome,different)&&!different);
    auto exact=light.snapshot({-2,-1,3});
    assert(exact.has_biomes);
    for(size_t n=0;n<raw.size();++n)assert(exact.biomes.at(n)==raw[n]);
    std::vector<uint32_t> uniform_values(biome_cells,223);SectionBiomes uniform_biome;
    assert(uniform_biome.assign(uniform_values.data(),uniform_values.size())&&uniform_biome.bits()==0);
    WorldLighting sizing;
    assert(sizing.apply_column(0,0,-2,p,changed)&&sizing.set_biomes({0,-1,0},uniform_biome,different));
    WorldLighting pressure(sizing.bytes()+1,4);
    assert(pressure.apply_column(0,0,-2,p,changed)&&pressure.set_biomes({0,-1,0},uniform_biome,different));
    const auto prior=pressure.bytes();const auto prior_light=pressure.sample(0,-16,0);
    assert(!pressure.set_biomes({0,-1,0},biome,different)&&pressure.bytes()==prior);
    assert(pressure.biome({0,-1,0},0,0,0,id)&&id==223);
    assert(pressure.erase_biomes({0,-1,0})&&!pressure.biome({0,-1,0},0,0,0,id)&&pressure.sample(0,-16,0)==prior_light);
    assert(exact.biomes.at(0)==100); // old snapshot immutable
    WorldLighting tiny(1,1);
    changed={{1,1,1}};
    assert(!tiny.apply_column(-1,3,-2,p,changed)&&tiny.sections()==0&&changed.size()==1);
    p[1].sky.bytes.pop_back();
    auto old=light.bytes();assert(!light.apply_column(-1,3,-2,p,changed)&&light.bytes()==old);
    changed.clear();light.erase_column(-2,3,&changed);
    assert(changed.size()==1&&changed[0].y==-1);
    assert(!light.biome({-2,-1,3},0,0,0,id)&&light.sections()==1);
    light.clear();assert(!light.snapshot({-2,-1,3}).valid()&&light.bytes()==0);
    // Full 17x17 chunk radius8, 24 section data and 2 boundary layers.
    WorldLighting wide;
    std::vector<SectionLightPatch> uniform(26);
    for(auto& q:uniform){q.sky={LightKind::zero,{}};q.block={LightKind::zero,{}};}
    for(int z=-8;z<=8;++z)for(int x=-8;x<=8;++x){
        assert(wide.apply_column(x,z,-5,uniform,changed));
        for(int y=-4;y<20;++y)assert(wide.set_biomes({x,y,z},uniform_biome,different));
    }
    assert(wide.sections()==7514&&wide.bytes()<24u*1024u*1024u);
    std::cout<<"R8 uniform light+biomes records="<<wide.sections()<<" accounted bytes="<<wide.bytes()<<"\n";
    std::cout<<"bounded sky/block nibble store, border, unknown/zero, biome cells and lifecycle PASS\n";
}
