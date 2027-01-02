#include "mc_protocol.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
    // One unchanged old single-value block state, plus old nonuniform 4^3
    // biome palette; exact implicit packed word length (1 bit, 64 samples).
    Bytes old{0x10,0,0,0,0};put_var(old,8633);old.push_back(1);put_var(old,2);put_var(old,3);put_var(old,7);
    for(int i=0;i<8;++i)old.push_back(0xaa);
    old.push_back(0xfe); // next packet field, not part of section
    size_t off=0;std::vector<uint32_t> states;SectionBiomes biome;
    assert(decode_version_section(777,old,off,states,biome)&&off==old.size()-1&&states.size()==4096&&states[0]==9045);
    // Each received low-order X sample maps to a 4-block-wide cell.
    assert(biome.at(0)==3&&biome.at(3)==3&&biome.at(4)==7&&biome.at(7)==7&&biome.at(8)==3&&biome.at(15)==7);
    auto previous=states;off=0;auto truncated=old;truncated.resize(old.size()-2);
    assert(!decode_version_section(777,truncated,off,states,biome)&&off==0&&states==previous);
    // Official 1.21.11 LevelChunkSection: one BE16 block count, no separate
    // fluid count. Same fixed-size long storage and 64-cell biome grid.
    Bytes legacy{0x10,0,0};put_var(legacy,1);legacy.push_back(1);put_var(legacy,2);put_var(legacy,3);put_var(legacy,7);
    for(int i=0;i<8;++i)legacy.push_back(0xaa);
    legacy.push_back(0xfc);off=0;
    assert(decode_version_section(774,legacy,off,states,biome)&&off==legacy.size()-1&&states.size()==4096&&states[0]==1);
    assert(biome.at(0)==3&&biome.at(4)==7&&biome.at(4095)==7);
    previous=states;off=0;legacy.resize(legacy.size()-2);
    assert(!decode_version_section(774,legacy,off,states,biome)&&off==0&&states==previous);
    // Current native 779 per-block specification remains exact (singleton).
    Bytes current{0,0,0,0,0,0,0,9};off=0;
    assert(decode_version_section(779,current,off,states,biome)&&off==current.size()&&states[0]==0&&biome.at(4095)==9);
    std::puts("Decoded exact 777 block normalization and received coarse biome expansion; 779 section regression PASS");
}
