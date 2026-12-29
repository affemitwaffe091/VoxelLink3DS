#include "world.hpp"
#include "mesh.hpp"
#include "gameplay.hpp"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>

namespace {
mc::BlockCell query(void* p,int32_t x,int32_t y,int32_t z){
    const auto& w=*static_cast<mc::World*>(p);
    auto state=w.block(x,y,z);
    return {state,w.has_section(mc::section_position(x,y,z)),state!=0,state!=0};
}
}
int main(){
    mc::World world{1024*1024,16};
    std::array<mc::BlockState,mc::SECTION_VOLUME> blocks{};
    for(int z=0;z<16;++z)for(int x=0;x<16;++x)blocks[mc::section_index(x,0,z)]=1;
    assert(world.put_section({0,0,0},blocks.data()));
    blocks.fill(0);assert(world.put_section({0,1,0},blocks.data()));
    auto mesh=mc::build_section_mesh(world,{0,0,0});
    assert(mesh.complete && mesh.vertices.size()>0 && mesh.opaque_vertices==mesh.vertices.size());
    mc::Gameplay player;assert(player.spawn({8.5,4,8.5},0,0));
    mc::WorldQuery q{&world,query,nullptr};
    for(int n=0;n<40;++n)player.update(.05,{},q);
    assert(std::abs(player.player().position.y-1)<.01 && player.player().on_ground);
    mc::Input in{};in.forward=.5f;for(int n=0;n<10;++n)player.update(.05,in,q);
    assert(player.player().position.z>8.5 && player.player().position.z<16);
    printf("Local engine integration: %zu sections, %zu mesh vertices, landed y=%.2f moved z=%.2f\n",world.section_count(),mesh.vertices.size(),player.player().position.y,player.player().position.z);
}
