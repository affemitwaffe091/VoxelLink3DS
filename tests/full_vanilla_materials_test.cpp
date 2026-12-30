#include "full_vanilla_materials.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <cstdlib>
using namespace mc;
int main(int argc,char** argv){
 assert(argc>=2);FullVanillaMaterials m;std::ifstream f(argv[1],std::ios::binary);
 assert(m.load(f,779));auto s=m.stats();
 printf("states=%zu bound=%zu air=%zu unknown=%zu materials=%zu tiles=%zu atlas=%zuB\n",s.states,s.bound,s.air,s.unknown,s.materials,s.tiles,m.atlas().pixels().size());
 assert(m.is_air(0)&&s.bound&&s.air&&s.unknown);
 World w;
 for(int i=2;i<argc;++i){auto id=std::strtoul(argv[i],nullptr,10);assert(m.has_asset(id));assert(w.set_block(i-1,1,1,id));}
 if(argc>2){
  auto mesh=build_compact_mesh(capture_section_mesh(w,{0,0,0}),m.atlas(),48000,FullVanillaMaterials::style_cb,&m,FullVanillaMaterials::tile_cb,&m,0,FullVanillaMaterials::geometry_cb,&m,FullVanillaMaterials::alpha_cb,&m,FullVanillaMaterials::tint_cb,&m,FullVanillaMaterials::uv_cb,&m);
  assert(mesh.stats.complete&&mesh.stats.quads&&mesh.stats.opaque_vertices&&mesh.stats.opaque_vertices<mesh.vertices.size());
  printf("PASS city mixed source mesh %zu quads, %zu opaque vertices, %zu total\n",mesh.stats.quads,mesh.stats.opaque_vertices,mesh.vertices.size());
 }
}
