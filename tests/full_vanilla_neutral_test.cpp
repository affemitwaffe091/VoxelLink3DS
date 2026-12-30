#include "full_vanilla_materials.hpp"
#include <cassert>
#include <cstdio>
#include <sstream>
using namespace mc;
int main(){
    std::string b="VFT1";
    auto u8=[&](unsigned v){b.push_back(char(v&255));};
    auto u16=[&](unsigned v){u8(v);u8(v>>8);};
    auto u32=[&](unsigned v){u16(v);u16(v>>16);};
    u32(779);u32(4);u32(4);u32(3);
    for(auto i:{1,0,2,3}){u16(i);}u8(1);u8(0);u8(0);u8(0);
    for(unsigned material=2;material<=3;++material){
        u8(material==2?7:5);u8(1);
        for(unsigned v:{0,0,0,16,16,16})u8(v);
        for(unsigned face=0;face<6;++face){
            u16(material-1);for(unsigned v:{0u,0u,16u,16u,0xe4u,1u,material==2?0u:2u,0u})u8(v);
        }
    }
    for(unsigned t=0;t<3;++t)for(unsigned i=0;i<256;++i){u8(60+t*40);u8(90+i%16);u8(100);u8(t==2?144:255);}
    FullVanillaMaterials m;std::istringstream input(b);assert(m.load(input,779));
    auto stats=m.stats();assert(stats.states==4&&stats.unknown==1&&stats.air==1&&stats.bound==2&&stats.tiles==3);
    assert(m.is_air(0)&&!m.has_asset(1)&&m.has_asset(2));assert(m.style(2).occludes&&m.style(2).merge&&!m.style(3).occludes&&m.style(3).blended);
    for(size_t n=0;n<b.size();n+=17){std::istringstream bad(b.substr(0,n));assert(!m.load(bad,779)&&m.stats().bound==2);}
    std::istringstream trailing(b+"x");assert(!m.load(trailing,779));std::istringstream wrong(b);assert(!m.load(wrong,778));
    World w;std::array<BlockState,SECTION_VOLUME> states{};states[section_index(1,1,1)]=2;states[section_index(3,1,1)]=3;assert(w.put_section({0,0,0},states.data()));
    auto mesh=build_compact_mesh(capture_section_mesh(w,{0,0,0}),m.atlas(),48000,m.style_cb,&m,m.tile_cb,&m,0,m.geometry_cb,&m,m.alpha_cb,&m,m.tint_cb,&m,m.uv_cb,&m);
    assert(mesh.stats.complete&&mesh.stats.quads==12&&mesh.stats.opaque_vertices==36&&mesh.vertices.size()==72);
    std::puts("PASS neutral bounded full material stream, transactional refusals and opaque/translucent geometry");
}
