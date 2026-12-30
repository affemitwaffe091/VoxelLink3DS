#include "bench_material.hpp"
#include "bench_worlds.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
    TextureAtlas atlas;assert(bench_atlas(atlas));std::array<BlockState,SECTION_VOLUME> data{};
    for(unsigned scene=0;scene<unsigned(BenchWorld::count);++scene){
        auto kind=BenchWorld(scene);World w(24*1024*1024,16384);
        for(auto p:bench_positions(4)){generate_bench_section(kind,p,data);assert(w.put_section(p,data.data()));}
        uint64_t hash=1469598103934665603ull;size_t vertices=0;
        auto add=[&](uint64_t v){hash=(hash^v)*1099511628211ull;};
        for(const auto& row:w.sections()){
            auto m=build_compact_mesh(capture_section_mesh(w,row.first),atlas,48000,bench_style,nullptr,nullptr,nullptr,0,bench_geometry,nullptr,bench_alpha,nullptr);
            assert(m.stats.complete);
            add(m.stats.faces);add(m.stats.quads);add(m.stats.opaque_vertices);add(m.vertices.size());vertices+=m.vertices.size();
            for(auto v:m.vertices){add(uint16_t(v.x));add(uint16_t(v.y));add(uint16_t(v.z));add(v.r);add(v.g);add(v.b);add(v.a);add(uint16_t(v.u));add(uint16_t(v.v));add(uint16_t(v.pad));}
        }
        std::printf("%s %zu %016llx\n",bench_world_name(kind),vertices,(unsigned long long)hash);
    }
}
