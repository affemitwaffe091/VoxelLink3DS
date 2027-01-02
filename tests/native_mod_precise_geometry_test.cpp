#include "mod_material.hpp"
#include "full_vanilla_materials.hpp"
#include <cassert>
#include <fstream>
#include <sstream>
#include <cstdio>
using namespace mc;
namespace {bool raster(const ModTexture&,ModTexturePixels& p,void*){p.fill(255);return true;}
const char* model=R"(VLM2
texture neutral:block/stone assets/neutral/textures/block/stone.png 16 16
model neutral:block/angled -
geometry neutral:block/angled elements
boxq4 neutral:block/angled 0 64 0 64 192 128 192 0
boxrotation neutral:block/angled 0 128 0 128 1 2 1
boxfaceq4 neutral:block/angled 0 0 0 8 16 248 240 neutral:block/stone 1
boxfaceq4 neutral:block/angled 0 1 0 0 0 256 256 neutral:block/stone 0
model neutral:block/plane -
geometry neutral:block/plane elements
boxq4 neutral:block/plane 0 1 121 3 255 121 253 1
boxfaceq4 neutral:block/plane 0 3 0 1 3 255 253 neutral:block/stone 0
model neutral:block/overhang -
geometry neutral:block/overhang elements
boxq4 neutral:block/overhang 0 0 0 0 256 256 256 1
boxrotation neutral:block/overhang 0 128 128 128 1 2 1
boxfaceq4 neutral:block/overhang 0 0 1 0 0 256 256 neutral:block/stone 0
END
)";}
int main(int argc,char** argv){assert(argc==1||argc==2);ModAssetCatalog c;std::istringstream input(model);assert(c.load(input));ModMaterialAtlas atlas;assert(atlas.initialize());
 assert(atlas.bind_models(0x10000000,c,{{"neutral:block/angled",{}}},raster,nullptr));const auto& a=atlas.geometry(0x10000000)->front();assert(a.precise_pos&&!a.shade&&!a.overhang&&a.transformed.size()==24&&a.faces[0].precise_uv&&!a.faces[0].cull);assert((a.faces[0].uv_q4==std::array<uint16_t,4>{8,16,248,240}));assert((a.transformed[0]==std::array<int16_t,3>{0,0,128}));assert((a.transformed[1]==std::array<int16_t,3>{0,128,128}));assert((a.transformed[2]==std::array<int16_t,3>{128,128,256}));
 assert(atlas.bind_models(0x10000001,c,{{"neutral:block/angled",{0,1,0,true}}},raster,nullptr));const auto& r=atlas.geometry(0x10000001)->front();assert(r.faces[4].tile&&r.transformed.size()==24);bool found=false;for(unsigned i=16;i<20;++i)found|=r.transformed[i]==std::array<int16_t,3>{128,0,0};assert(found);
 assert(atlas.bind_models(0x10000002,c,{{"neutral:block/plane",{}}},raster,nullptr));const auto& p=atlas.geometry(0x10000002)->front();assert(p.from_q4[0]==1&&p.from_q4[1]==121&&p.to_q4[1]==121&&p.transformed.empty());
 assert(atlas.bind_models(0x10000003,c,{{"neutral:block/overhang",{}}},raster,nullptr));const auto& o=atlas.geometry(0x10000003)->front();assert(o.overhang&&!o.faces[0].cull&&o.transformed[0][0]==-128);
 std::string bad(model);auto i=bad.find(" 8 16 248 240 ");assert(i!=bad.npos);bad.replace(i,std::string(" 8 16 248 240 ").size()," 8 16 257 240 ");std::istringstream invalid(bad);assert(!c.load(invalid)&&c.model_count()==3);
 if(argc==2){FullVanillaMaterials base;std::ifstream f(std::string(argv[1])+"/full-vanilla-native.vft",std::ios::binary);assert(base.load(f,779));assert(base.bind_native_mod_materials(atlas,{{0x10000000,FluidKind::complex},{0x10000001,FluidKind::complex},{0x10000002,FluidKind::complex},{0x10000003,FluidKind::complex}}));const auto* g=FullVanillaMaterials::geometry_cb(0x10000000,&base);assert(g&&g->front().transformed==a.transformed&&!base.style(0x10000000).occludes&&!base.style(0x10000003).occludes);World world;world.set_block(2,2,2,0x10000000);world.set_block(3,2,2,0x10000001);world.set_block(4,2,2,0x10000002);world.set_block(5,2,2,0x10000003);auto snap=capture_section_mesh(world,{0,0,0});auto mesh=build_compact_mesh(snap,base.atlas(),4096,FullVanillaMaterials::style_cb,&base,FullVanillaMaterials::tile_cb,&base,0,FullVanillaMaterials::geometry_cb,&base,FullVanillaMaterials::alpha_cb,&base,FullVanillaMaterials::tint_cb,&base,FullVanillaMaterials::uv_cb,&base);assert(mesh.stats.complete&&mesh.stats.quads==6&&mesh.vertices.size()==36);
 // Weighted alternatives remain snapshot-only, have the same conservative
 // visual occlusion/fluid behavior, and use globally unique private aliases.
 ModMaterialAtlas weighted;assert(weighted.initialize());assert(weighted.bind_models(0x10000010,c,{{"neutral:block/angled",{}}},raster,nullptr));assert(weighted.bind_models(0xe0000000,c,{{"neutral:block/plane",{}}},raster,nullptr));const auto before=base.external_states();std::vector<NativeModMaterialBinding> variants{{0x10000010,FluidKind::complex,0x10000010,1},{0x10000010,FluidKind::complex,0xe0000000,3}};
 auto conflict=variants;conflict[1].fluid=FluidKind::solid;assert(!base.bind_native_mod_materials(weighted,conflict)&&base.external_states()==before&&base.external_variants()==0);assert(base.bind_native_mod_materials(weighted,variants)&&base.external_states()==before+1&&base.external_variants()==1);
 World w;std::vector<uint32_t> voxels(SECTION_VOLUME,0x10000010);assert(w.put_section({0,0,0},voxels.data()));auto one=capture_section_mesh(w,{0,0,0}),two=one;const auto changed=base.apply_weighted_variants(one);assert(changed>2000&&changed<4096&&base.apply_weighted_variants(two)==changed&&one.states==two.states&&w.block(0,0,0)==0x10000010);assert(base.has_asset(0xe0000000)&&!base.style(0xe0000000).occludes);
 }
 puts("Native precise static geometry fractional Q4/flat face, shade=false, actual 45deg rescale and cardinal UV rotation, overhang, no fake cull, transactional refusal PASS");}
