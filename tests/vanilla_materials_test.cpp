#include "vanilla_materials.hpp"
#include "compact_atlas.hpp"
#include <cassert>
#include <sstream>
#include <cstdio>
#include <fstream>
using namespace mc;
static bool raster(const ModTexture&,ModTexturePixels& p,void*){for(size_t i=0;i<p.size();i+=4){p[i]=90;p[i+1]=130;p[i+2]=40;p[i+3]=255;}return true;}
static bool local_raster(const ModTexture& t,ModTexturePixels& p,void* ctx){
 auto root=static_cast<const std::string*>(ctx);std::ifstream in(*root+t.path,std::ios::binary);
 return load_mod_png16(in,p);
}
int main(int argc,char** argv){
 if(argc==2){
  std::string root=std::string(argv[1])+"/";ModAssetCatalog c;std::ifstream f(root+"catalog.vlm");assert(c.load(f));
  std::istringstream rows("VMS1 779\n0 minecraft:air -\n26 demo:fixture lit=true\n27 demo:complex color=blue,shape=base\n");
  VanillaMaterials local;assert(local.load(rows,c,779,local_raster,&root));
  assert(local.stats().bound==2&&local.stats().diagnostic==0&&local.stats().air==1);
  assert(local.tile(26,0,-1)!=0&&local.tile(26,1,1)!=local.tile(26,0,-1));
  assert(local.style(26).blended&&!local.style(26).occludes);
  assert(VanillaMaterials::geometry_cb(27,&local));
  auto t=local.tile(26,0,-1);AtlasRect rect;assert(local.atlas().find(t,rect));
  auto& pixels=local.atlas().pixels();auto off=((rect.y+4)*local.atlas().side()+rect.x+3)*4;
  assert(pixels[off]==39&&pixels[off+1]==44&&pixels[off+2]==49&&pixels[off+3]==237);
  puts("PASS authorized generated PNG catalog -> exact state/face/alpha/geometry and atlas source pixels");
  return 0;
 }
 // Locally generated neutral model catalog; not actual Minecraft assets.
 ModAssetCatalog catalog; // diagnostic operation accepts missing local pack.
 VanillaMaterials v;
 std::istringstream rows("VMS1 779\n0 minecraft:air -\n1 minecraft:stone -\n9 minecraft:grass_block snowy=false\n27 minecraft:water level=0\n");
 assert(v.load(rows,catalog,779,nullptr,nullptr,true));
 assert(v.stats().rows==4&&v.stats().air==1&&v.stats().diagnostic==3&&v.stats().bound==0);
 assert(!v.style(0).visible&&v.style(1).occludes&&v.style(9).g>v.style(9).r&&v.style(27).blended&&!v.style(27).occludes);
 assert(v.style(99).visible&&!v.style(99).occludes);
 World w;assert(w.set_block(1,1,1,1)&&w.set_block(2,1,1,27));
 auto m=build_compact_mesh(capture_section_mesh(w,{0,0,0}),v.atlas(),48000,VanillaMaterials::style_cb,&v,VanillaMaterials::tile_cb,&v,0,VanillaMaterials::geometry_cb,&v,VanillaMaterials::alpha_cb,&v);
 assert(m.stats.complete&&m.stats.opaque_vertices&&m.stats.opaque_vertices<m.vertices.size());
 std::istringstream bad("VMS1 780\n0 minecraft:air -\n");
 assert(!v.load(bad,catalog,779,raster,nullptr,true)&&v.stats().rows==4);
 std::istringstream dup("VMS1 779\n0 minecraft:air -\n1 minecraft:stone -\n1 minecraft:dirt -\n");
 assert(!v.load(dup,catalog,779,nullptr,nullptr,true));
 std::istringstream noair("VMS1 779\n1 minecraft:stone -\n");
 assert(!v.load(noair,catalog,779,nullptr,nullptr,true));
 puts("PASS exact state mapping, explicit diagnostics, air sentinel, mixed opaque/blended mesh, transactional malformed rejection");
}
