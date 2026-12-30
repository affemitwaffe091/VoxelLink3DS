#include "mesh_dirty_batch.hpp"
#include "bench_material.hpp"
#include "bench_worlds.hpp"
#include <cassert>
#include <cstdio>
#include <map>
using namespace mc;
static uint64_t geometry(const World&w,SectionPos p,const TextureAtlas& atlas){
    auto m=build_compact_mesh(capture_section_mesh(w,p),atlas,48000,bench_style,nullptr,nullptr,nullptr,0,bench_geometry,nullptr,bench_alpha,nullptr);
    assert(m.stats.complete);
    uint64_t h=1469598103934665603ull;
    auto add=[&](uint64_t v){h=(h^v)*1099511628211ull;};
    add(m.stats.faces);add(m.stats.quads);add(m.stats.opaque_vertices);add(m.vertices.size());
    for(const auto& v:m.vertices){
        add(uint16_t(v.x));add(uint16_t(v.y));add(uint16_t(v.z));add(v.r);add(v.g);add(v.b);add(v.a);
        add(uint16_t(v.u));add(uint16_t(v.v));add(uint16_t(v.pad));
    }
    return h;
}
int main(){
    TextureAtlas atlas;assert(bench_atlas(atlas));World base;
    std::array<BlockState,SECTION_VOLUME> data{};
    for(int x=-1;x<=1;++x)for(int z=-1;z<=1;++z)for(int y=0;y<3;++y){
        SectionPos p{x,y,z};generate_bench_section(BenchWorld::buildings,p,data);assert(base.put_section(p,data.data()));
    }
    World before=base,after=base;std::map<SectionPos,uint64_t> immediate,batched;
    for(const auto& row:base.sections())immediate[row.first]=geometry(base,row.first,atlas);
    batched=immediate;
    size_t immediate_builds=0,batched_builds=0;MeshDirtyBatch batch;
    for(int i=0;i<128;++i){
        // Repeated edits along both sides of a horizontal seam and at a
        // vertical seam in actual generated textured geometry.
        const int x=i%2?15:16,y=i%3?15:16,z=(i/3)%16;
        const auto value=before.block(x,y,z)?0u:5u;
        assert(before.set_block(x,y,z,value)&&after.set_block(x,y,z,value));
        MeshDirtyBatch one;assert(one.block(x,y,z));assert(batch.block(x,y,z));
        for(auto p:one.affected())if(before.has_section(p)){immediate[p]=geometry(before,p,atlas);++immediate_builds;}
    }
    for(auto p:batch.affected())if(after.has_section(p)){batched[p]=geometry(after,p,atlas);++batched_builds;}
    size_t verified=0;
    for(const auto& row:after.sections()){
        auto p=row.first;auto exact=geometry(after,p,atlas);assert(immediate.at(p)==exact&&batched.at(p)==exact);++verified;
    }
    assert(batched_builds<immediate_builds);
    std::printf("128 actual generated building edits: immediate=%zu batched=%zu; exact final compact vertex/UV/material hashes %zu/%zu PASS\n",immediate_builds,batched_builds,verified,after.section_count());
}
