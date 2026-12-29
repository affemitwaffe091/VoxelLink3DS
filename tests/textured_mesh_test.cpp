#include "textured_mesh.hpp"
#include "atlas_fixture.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace mc;
int main(){
    TextureAtlas atlas;assert(atlas.initialize(32,8));
    auto a=diagnostic_tile(1,8),b=diagnostic_tile(2,8);
    // Non-symmetric channel and row sentinel, validates row + channel order.
    a[0]=11;a[1]=22;a[2]=33;a[3]=44;
    assert(atlas.insert(1,a.data(),a.size()));
    assert(atlas.insert(2,b.data(),b.size()));
    std::vector<std::uint8_t> gpu(atlas.pixels().size(),0);
    assert(pack_pica_atlas_rgba8(atlas,gpu.data(),gpu.size()));
    assert(!pack_pica_atlas_rgba8(atlas,gpu.data(),gpu.size()-1));
    // Independent reverse Morton decode: for each sequential pixel, extract
    // bits from the index, then calculate expected top-down CPU position.
    for(unsigned ty=0;ty<4;++ty)for(unsigned tx=0;tx<4;++tx)
        for(unsigned m=0;m<64;++m){
            unsigned x=tx*8+(m&1)+((m&4)>>1)+((m&16)>>2);
            unsigned gy=ty*8+((m&2)>>1)+((m&8)>>2)+((m&32)>>3);
            auto src=(std::size_t(gy)*32+x)*4;
            auto dst=(std::size_t(ty)*4*64+tx*64+m)*4;
            for(unsigned c=0;c<4;++c)assert(gpu[dst+c]==atlas.pixels()[src+3-c]);
        }
    World world;
    assert(world.set_block(1,1,1,1));
    assert(world.set_block(2,1,1,1));
    auto snapshot=capture_section_mesh(world,{0,0,0});
    auto flat=build_snapshot_mesh(snapshot);
    auto mesh=build_textured_snapshot_mesh(snapshot,atlas);
    assert(flat.faces==10&&flat.quads==6);
    assert(mesh.stats.complete&&mesh.stats.faces==flat.faces&&mesh.stats.quads==flat.faces);
    assert(mesh.vertices.size()==60&&mesh.stats.opaque_vertices==60);
    AtlasRect rect;assert(atlas.find(1,rect));
    for(auto v:mesh.vertices){
        assert(v.u==rect.u0||v.u==rect.u1);
        assert(v.v==1.f-rect.v0||v.v==1.f-rect.v1);
    }
    assert(!build_textured_snapshot_mesh(snapshot,atlas,36).stats.complete);
    assert(build_textured_snapshot_mesh(snapshot,atlas,36).vertices.empty());
    // Unavailable state does not create fabricated geometry/material; fallback
    // must resolve to an actually registered tile.
    assert(world.set_block(3,1,1,99));snapshot=capture_section_mesh(world,{0,0,0});
    assert(!build_textured_snapshot_mesh(snapshot,atlas).stats.complete);
    auto fallback=build_textured_snapshot_mesh(snapshot,atlas,48000,nullptr,nullptr,nullptr,nullptr,2);
    assert(fallback.stats.complete&&fallback.stats.faces==14&&fallback.vertices.size()==84);
    World demo(2*1024*1024,4);TextureAtlas demo_atlas;
    assert(mc_test::atlas_fixture(demo,demo_atlas));
    auto demo_mesh=build_textured_snapshot_mesh(capture_section_mesh(demo,{0,0,0}),demo_atlas);
    assert(demo_mesh.stats.complete);
    printf("Standalone diagnostic scene: %zu vertices, %zu vertex bytes, %zu atlas bytes\n",demo_mesh.vertices.size(),demo_mesh.vertices.size()*sizeof(TexturedVertex),demo_atlas.pixels().size());
    puts("PASS shared-quad textured mesh + exact PICA RGBA8 storage model");
}
