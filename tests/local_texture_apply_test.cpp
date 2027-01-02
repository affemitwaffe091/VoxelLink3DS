#include "full_vanilla_materials.hpp"
#include "texture_override.hpp"
#include <cassert>
#include <fstream>
#include <cstdio>
using namespace mc;
static void check(FullVanillaMaterials& m,BlockState state,const std::array<uint8_t,4>& expected){
 assert(m.has_asset(state));auto id=FullVanillaMaterials::tile_cb(state,1,1,&m);AtlasRect rect;assert(id&&m.atlas().find(id,rect)&&rect.size==16);
 const auto& pixels=m.atlas().pixels();unsigned side=m.atlas().side();
 for(unsigned y=0;y<16;++y)for(unsigned x=0;x<16;++x){
  size_t offset=((rect.y+y)*side+rect.x+x)*4;
  for(unsigned c=0;c<4;++c)assert(pixels[offset+c]==expected[c]);
 }
}
int main(int argc,char** argv){
 assert(argc==4);FullVanillaMaterials baseline,candidate;
 std::ifstream a(argv[1],std::ios::binary),b(argv[2],std::ios::binary);
 assert(baseline.load(a,779)&&candidate.load(b,779));
 check(baseline,1,{11,22,33,255});check(candidate,1,{200,25,90,255});
 check(baseline,2,{80,100,120,255});check(candidate,2,{80,100,120,255});
 World w;assert(w.set_block(1,1,1,1));auto sample=capture_section_mesh(w,{0,0,0});
 auto mesh=build_compact_mesh(sample,candidate.atlas(),48000,FullVanillaMaterials::style_cb,&candidate,FullVanillaMaterials::tile_cb,&candidate,0,FullVanillaMaterials::geometry_cb,&candidate,FullVanillaMaterials::alpha_cb,&candidate);
 assert(mesh.stats.complete&&mesh.stats.quads==6&&mesh.stats.opaque_vertices==36);
 auto id=FullVanillaMaterials::tile_cb(1,1,1,&candidate);AtlasRect tile;assert(candidate.atlas().find(id,tile));
 for(auto v:mesh.vertices){auto p=compact_to_float(v);assert(p.u>=tile.u0-0.00004f&&p.u<=tile.u1+0.00004f&&p.v>=1-tile.v1-0.00004f&&p.v<=1-tile.v0+0.00004f);}
 TextureOverrideManifest manifest;std::ifstream manifest_in(argv[3]);assert(read_texture_override_manifest(manifest_in,manifest));
 std::string base_hash;assert(hash_vft_stream(a,base_hash)&&base_hash==manifest.base_sha256);
 TextureOverridePatch patch;assert(verify_texture_override(a,b,manifest,patch)&&patch.tiles.size()==1);
 auto invalid=patch;invalid.tiles[0].after[3]=0;assert(!baseline.apply_texture_override(invalid));
 check(baseline,1,{11,22,33,255});
 const auto original=baseline.atlas().pixels();
 assert(baseline.apply_texture_override(patch));check(baseline,1,{200,25,90,255});check(baseline,2,{80,100,120,255});
 assert(baseline.atlas().pixels()==candidate.atlas().pixels()); // includes all gutters/layout
 assert(!baseline.apply_texture_override(patch)); // old pixels mismatch
 assert(baseline.apply_texture_override(patch,true)&&baseline.atlas().pixels()==original);
 puts("Actual projected native candidate catalog: selected tile all256 pixels replaced, independent tile unchanged, six mesh faces resolve replacement PASS");
}
