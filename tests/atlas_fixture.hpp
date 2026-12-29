#pragma once
#include "world.hpp"
#include "atlas.hpp"
#include "textured_mesh.hpp"
namespace mc_test {
inline bool atlas_fixture(mc::World& world,mc::TextureAtlas& atlas){
    std::vector<mc::BlockState> blocks(mc::SECTION_VOLUME,0);
    for(unsigned z=1;z<15;++z)for(unsigned x=1;x<15;++x){
        unsigned h=1+(x*3+z*5)%4;
        for(unsigned y=0;y<h;++y) blocks[mc::section_index(x,y,z)]=(x+z)%3+1;
    }
    if(!world.put_section({0,0,0},blocks.data())||!atlas.initialize(256,16))return false;
    for(unsigned id=0;id<4;++id){
        auto p=mc::diagnostic_tile(id);if(!atlas.insert(id,p.data(),p.size()))return false;
    }
    return true;
}
}
