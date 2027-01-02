#include "banner_world.hpp"
#include "dynamic_textured_batch.hpp"
#include "full_vanilla_materials.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <set>
using namespace mc;
int main(int argc,char** argv){
 assert(argc==5);BannerPatternCatalog patterns;BannerDyeTable dyes;FullVanillaMaterials materials;
 std::ifstream a(argv[1],std::ios::binary),b(argv[2],std::ios::binary),c(argv[3],std::ios::binary);
 assert(patterns.load(a,779)&&patterns.has_back()&&patterns.patterns()==43&&dyes.load(b,779)&&dyes.count()==320&&materials.load(c,779));
 BannerVisual visual;visual.present=true;visual.patterns={{"minecraft:stripe_top","white"},{"minecraft:border","black"}};
 BannerTile f{},r{},rf{},rr{};std::ifstream oracle(argv[4],std::ios::binary);
 assert(oracle.read(reinterpret_cast<char*>(rf.data()),rf.size())&&oracle.read(reinterpret_cast<char*>(rr.data()),rr.size()));
 assert(patterns.compose_side("red",visual,false,f)==BannerComposeStatus::ok&&patterns.compose_side("red",visual,true,r)==BannerComposeStatus::ok&&f==rf&&r==rr&&f!=r);
 BannerTileCache cache;size_t supported=0;BlockState first=0;
 for(BlockState state=0;state<materials.stats().states;state++){
  auto dye=dyes.dye(state);if(!dye)continue;if(!first)first=state;
  assert(dyes.facing(state)>=0&&materials.approximate_dynamic(state));
  auto geo=FullVanillaMaterials::geometry_cb(state,&materials);assert(geo);
  BannerWorldInput input{state,&visual,geo,0,0,0};
  auto batch=build_banner_world_batch(patterns,dyes,cache,&input,1);
  assert(validate_dynamic_textured_mesh(batch.mesh,192));
  assert(batch.mesh.stats.complete&&batch.rendered==1&&batch.held==0&&batch.mesh.vertices.size()==12&&batch.atlas.count()==2);
  for(unsigned side=0;side<2;side++){
   AtlasRect rect;assert(batch.atlas.find(side,rect));
   std::set<std::pair<float,float>> corners;
   for(unsigned k=0;k<6;k++){auto v=batch.mesh.vertices[side*6+k];assert(v.x>=-1.1f&&v.x<=2.1f&&v.y>=-1.1f&&v.y<=2.1f&&v.z>=-1.1f&&v.z<=2.1f);
     assert((v.u==rect.u0||v.u==rect.u1)&&(v.v==1-rect.v0||v.v==1-rect.v1));corners.emplace(v.u,v.v);}
   assert(corners.size()==4);
   BannerTile ref;assert(patterns.compose_side(dye,visual,side!=0,ref)==BannerComposeStatus::ok);
   for(unsigned y=0;y<16;y++)for(unsigned x=0;x<16;x++)for(unsigned p=0;p<4;p++)assert(batch.atlas.pixels()[((rect.y+y)*batch.atlas.side()+rect.x+x)*4+p]==ref[(y*16+x)*4+p]);
  }
  ++supported;
 }
 assert(supported==320);
 std::array<BannerWorldInput,20> scene{};for(size_t i=0;i<scene.size();i++)scene[i]={first,&visual,FullVanillaMaterials::geometry_cb(first,&materials),double(i),0,0};
 auto bounded=build_banner_world_batch(patterns,dyes,cache,scene.data(),scene.size());
 assert(validate_dynamic_textured_mesh(bounded.mesh,192));
 assert(bounded.rendered==16&&bounded.held==4&&bounded.mesh.vertices.size()==192&&bounded.atlas.count()==32);
 visual.patterns[0].pattern="example:unknown";auto unknown=build_banner_world_batch(patterns,dyes,cache,scene.data(),1);assert(!unknown.rendered&&unknown.held==1&&unknown.mesh.vertices.empty());
 auto geo=FullVanillaMaterials::geometry_cb(0,&materials);BannerWorldInput bad{0,&visual,geo,0,0,0};auto held=build_banner_world_batch(patterns,dyes,cache,&bad,1);assert(!held.rendered&&held.held==1&&held.mesh.vertices.empty());
 std::printf("Actual owner front/back composition byte exact, all %zu banner states actual cloth planes and exact atlas UV corners/2 tiles PASS\n",supported);
}
