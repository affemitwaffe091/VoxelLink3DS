#include "native_item_projection.hpp"
#include "full_vanilla_materials.hpp"
#include "fluid_animation.hpp"
#include "block_texture_animations.hpp"
#include <cassert>
#include <cstdio>
#include <sstream>
int main(int argc,char** argv){
    assert(argc==2);mc::ResourceProgress p;std::vector<uint8_t> bytes;mc::NativeMaterialProjectionReport report;mc::NativeMaterialExtras extras;
    assert(mc::project_native_vanilla_materials(argv[1],779,p,bytes,report,true,&extras));
    std::istringstream input(std::string((const char*)bytes.data(),bytes.size()));
    mc::FullVanillaMaterials material;assert(material.load(input,779));
    auto stats=material.stats();assert(stats.bound==report.bound&&stats.air==report.air&&stats.unknown==report.unsupported&&stats.unknown>0);
    printf("Native VFT4: %u bound, %u air, %u explicit unsupported, %u weighted representative, %u multipart, %u materials, %u tiles, %zu bytes\n",report.bound,report.air,report.unsupported,report.weighted_representative,report.multipart,report.material_count,report.tile_count,bytes.size());
    assert(stats.approximate_dynamic==report.dynamic_approximate_states);printf("Sheet-resampled states %u, explicit dynamic proxies %u\n",report.sheet_resampled_states,report.dynamic_approximate_states);
    assert(stats.bound>10000&&material.requires_precise_positions()&&material.is_air(0)&&material.has_asset(1));
    std::istringstream vfa(std::string((const char*)extras.fluid_animation.data(),extras.fluid_animation.size()));mc::FluidAnimation anim;
    assert(anim.load(vfa,779,material.atlas())&&anim.count()==2);
    mc::FluidAnimationFrame a,b;assert(anim.frame(0,0,a)&&anim.frame(0,2,b)&&a.index!=b.index);
    std::istringstream vff(std::string((const char*)extras.flow_sprites.data(),extras.flow_sprites.size()));
    assert(material.load_flow_sprites(vff,779)&&material.flow_tile(mc::FluidKind::water));
    std::istringstream vtk(std::string((const char*)extras.biome_kinds.data(),extras.biome_kinds.size()));
    assert(material.load_biome_kinds(vtk,779));
    printf("Fluid animation validated: %zu bytes still, %zu bytes flow, %zu biome kind bytes\n",extras.fluid_animation.size(),extras.flow_sprites.size(),extras.biome_kinds.size());
    std::istringstream vba(std::string((const char*)extras.block_animations.data(),extras.block_animations.size()));mc::BlockTextureAnimations block;
    assert(block.load(vba,779,material.atlas())&&block.count()==report.animated_runtime_tiles&&block.count()>0);
    size_t calls=0;
    auto upload=[](void* c,const mc::BlockAnimationFrame& f){assert(f.tile&&f.rgba);++*static_cast<size_t*>(c);return true;};
    assert(block.changed(0,upload,&calls)==0&&calls==0);
    for(unsigned tick=1;tick<200;++tick)assert(block.changed(tick,upload,&calls,4)<=4);
    assert(calls>20);
    printf("Generic block animations: %zu runtime tiles, %u first frame tiles, %zu bounded changes\n",block.count(),report.animated_first_frame_tiles,calls);
    std::istringstream vww(std::string((const char*)extras.weighted_variants.data(),extras.weighted_variants.size()));
    assert(material.load_weighted_variants(vww,779)&&material.weighted_states()==report.weighted_runtime&&report.weighted_runtime>0);
    // First actual weighted state record, build exact isolated mesh snapshots.
    const auto* raw=extras.weighted_variants.data()+16;uint32_t state=uint32_t(raw[0])|(uint32_t(raw[1])<<8)|(uint32_t(raw[2])<<16)|(uint32_t(raw[3])<<24);
    mc::MeshSnapshot sample;sample.pos={-15,4,22};sample.states.assign(18*18*18,state);auto replay=sample;
    unsigned substitutions=material.apply_weighted_variants(sample);assert(substitutions>0&&substitutions<=4096&&material.apply_weighted_variants(replay)==substitutions&&sample.states==replay.states);
    assert(sample.states.front()==state&&sample.states.back()==state&&material.style(state).occludes);
    unsigned aliases=0;for(auto id:sample.states)if(id!=state){++aliases;assert((id&0xf0000000u)==mc::FullVanillaMaterials::weighted_alias_tag&&material.has_asset(id)&&material.style(id).occludes&&mc::FullVanillaMaterials::tile_cb(id,0,1,&material)!=0);}
    assert(aliases==substitutions);auto malformed=extras.weighted_variants;malformed.push_back(1);std::istringstream invalid(std::string((const char*)malformed.data(),malformed.size()));assert(!material.load_weighted_variants(invalid,779)&&material.weighted_states()==report.weighted_runtime);
    printf("Weighted actual static states: %u/%u, stable aliases %u in 4096 interior cells\n",report.weighted_runtime,report.weighted_representative,aliases);
    puts("Native projector and production material loader agree");
}
