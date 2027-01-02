#include "actor_skins.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <fstream>
using namespace mc;
int main(int argc,char**argv){
 assert(argc==2);ActorSkinCatalog catalog;std::ifstream in(argv[1],std::ios::binary);
 assert(catalog.load(in,779)&&catalog.models()==16&&catalog.equipment()==24&&catalog.atlas().side()==1024);
 const char* names[]={"player","zombie","skeleton","creeper","cow","pig","sheep","chicken","spider","enderman","villager","armor_stand","minecart","oak_boat","husk","stray"};
 for(auto* name:names){
  std::string type="minecraft:"+std::string(name);ActorSkinInput actor{};
  actor.exact_name=type.c_str();actor.allow_visual_default=true;
  auto mesh=catalog.build(actor,{});
  assert(mesh.supported&&mesh.mesh.stats.complete&&mesh.mesh.vertices.size()>=180&&mesh.mesh.vertices.size()<=16*36);
  for(auto v:mesh.mesh.vertices){assert(std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z));assert(v.u>=0&&v.u<=1&&v.v>=0&&v.v<=1);}
  actor.moving=true;actor.walk_phase=1.5;auto move=catalog.build(actor,{});assert(move.supported&&move.mesh.stats.complete);
  auto limited=catalog.build(actor,{},12);assert(!limited.supported&&limited.mesh.vertices.empty());
 }
 PlayerSkinPixels skin{};skin.height=64;skin.rgba.fill(255);
 assert(catalog.install_skin(5,skin,true)&&catalog.skin_available(5));
 ModTexturePixels icon{};icon.fill(255);catalog.begin_items();
 for(unsigned i=1;i<=ActorSkinCatalog::item_slots;++i)assert(catalog.item_tile(i,icon,false)>=0);
 assert(catalog.item_tile(99,icon,false)<0);
 puts("Expanded 16-species VAE parser, bounded geometry, 1024 atlas, skin and item residency PASS");
}
