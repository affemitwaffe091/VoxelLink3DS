#include "vanilla_materials.hpp"
#include "compact_atlas.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
using namespace mc;
static bool raster(const ModTexture& t,ModTexturePixels& p,void* context){
 auto root=static_cast<const std::string*>(context);
 std::ifstream input(*root+t.path,std::ios::binary);
 return load_mod_png16(input,p);
}
int main(int argc,char** argv){
 assert(argc==3);std::string root=std::string(argv[1])+"/";
 ModAssetCatalog c;std::ifstream catalog(root+"catalog.vlm");assert(c.load(catalog));
 std::ifstream states(argv[2]);VanillaMaterials v;assert(v.load(states,c,779,raster,&root,true));
 auto s=v.stats();printf("rows=%zu actual=%zu air=%zu unsupported=%zu diagnostics=%zu atlas_tiles=%zu bytes=%zu\n",s.rows,s.bound,s.air,s.unsupported,s.diagnostic,v.atlas().count(),v.atlas().pixels().size());
 assert(s.bound>0&&s.air>0&&s.diagnostic>0);
 assert(v.style(1).visible&&v.tile(1,0,-1)!=0&&v.style(1).occludes);
 assert(v.tile(9,1,1)!=0&&v.tile(9,1,-1)!=v.tile(9,1,1));
 assert(v.tile(140,1,1)!=v.tile(140,0,-1));
 World w;assert(w.set_block(1,1,1,1)&&w.set_block(2,1,1,9)&&w.set_block(3,1,1,140));
 auto m=build_compact_mesh(capture_section_mesh(w,{0,0,0}),v.atlas(),48000,VanillaMaterials::style_cb,&v,VanillaMaterials::tile_cb,&v,0,VanillaMaterials::geometry_cb,&v,VanillaMaterials::alpha_cb,&v);
 assert(m.stats.complete&&m.vertices.size()==84);
 puts("PASS actual local pack atlas and stone/grass/oak distinct faces -> culled section geometry");
}
