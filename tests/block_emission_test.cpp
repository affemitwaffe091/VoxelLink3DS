#include "block_emission.hpp"
#include "section_lighting.hpp"
#include <cassert>
#include <fstream>
#include <sstream>
#include <iostream>
using namespace mc;
int main(int argc,char** argv){
    BlockEmissionTable table;
    std::string fixture="VLE1";fixture.append({char(11),3,0,0,3,0,0,0,0,15,char(255)});
    std::istringstream input(fixture);assert(table.load(input,779,true)&&table.entries()==3);
    uint8_t before=9,after=9;assert(table.emission(1,before)&&before==15&&table.emission(0,after)&&after==0);
    assert(!table.emission(2,before)&&before==15);
    auto malformed=fixture;malformed.back()=16;std::istringstream bad(malformed);
    assert(!table.load(bad,779,true)&&table.entries()==3);
    std::istringstream unverified(fixture);assert(!table.load(unverified,779,false)&&!table.emission(0,after));
    if(argc==2){
        std::ifstream original(argv[1],std::ios::binary);
        assert(table.load(original,779,true)&&table.entries()==37840);
        assert(table.emission(9099,before)&&before==15&&table.emission(0,after)&&after==0);
    }
    WorldLighting lighting;std::vector<SectionPos> changed;
    std::vector<SectionLightPatch> data(3);
    for(auto& d:data){d.sky={LightKind::data,std::vector<uint8_t>(2048,0xff)};d.block={LightKind::data,std::vector<uint8_t>(2048,0xee)};}
    // Emit center on section edge: nearest columns/sections affected, distant stay known.
    for(int z=-1;z<=1;++z)for(int x=-1;x<=1;++x)assert(lighting.apply_column(x,z,5,data,changed));
    SectionBiomes biomes;std::vector<uint32_t> raw(biome_cells,223);assert(biomes.assign(raw.data(),raw.size()));bool diff=false;
    assert(lighting.set_biomes({0,6,0},biomes,diff)&&diff);
    auto old=lighting.snapshot({0,6,0});
    assert(lighting.sample(0,102,2)==uint16_t(768|15|(14<<4)));
    assert(lighting.invalidate_block_light(0,102,3,15,changed)&&!changed.empty()&&changed.size()<=27);
    assert(lighting.sample(0,102,2)==uint16_t(256|15)); // known sky, unknown block
    assert(lighting.sample(16,102,2)==uint16_t(768|15|(14<<4))); // >15 from emitter
    assert(old.cells[((6+1)*18+2+1)*18+1]==uint16_t(768|15|(14<<4)));
    uint32_t biome=0;assert(lighting.biome({0,6,0},0,6,2,biome)&&biome==223);
    assert(lighting.invalidate_block_light(0,102,3,15,changed)&&changed.empty());
    // New server-authoritative plane restores exact known zero, not local guess.
    data[1].sky={};data[1].block={LightKind::zero,{}};
    data[0]={};data[2]={};
    assert(lighting.apply_column(0,0,5,data,changed)&&changed.size()==1);
    assert(lighting.sample(0,102,2)==uint16_t(768|15));
    assert(!lighting.invalidate_block_light(INT32_MAX,0,0,15,changed));
    assert(!lighting.invalidate_block_light(0,0,0,16,changed));
    // Known-zero block-only record can be wholly retired if no remaining metadata.
    WorldLighting single;std::vector<SectionLightPatch> zero(1);zero[0].block={LightKind::zero,{}};
    assert(single.apply_column(0,0,0,zero,changed)&&single.sections()==1);
    assert(single.invalidate_block_light(0,0,0,1,changed)&&single.sections()==0&&single.bytes()==0);
    std::cout<<"Known emitter change marks affected blocklight unknown, restores actual server value, sky/biomes unchanged PASS\n";
}
