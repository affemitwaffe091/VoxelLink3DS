#include "world_actor_art.hpp"
#include "actor_skins.hpp"
#include <cassert>
#include <fstream>
#include <sstream>
#include <cmath>
#include <cstdio>
using namespace mc;
int main(int argc,char** argv){
 assert(argc==3);WorldActorArt art;std::ifstream source(argv[1],std::ios::binary);assert(art.load(source,779)&&art.paintings()==51&&art.tiles().size()==338&&art.back_tile()==321&&art.orb_tile()==322);
 ActorSkinCatalog catalog;std::ifstream models(argv[2],std::ios::binary);assert(catalog.load(models,779)&&catalog.attach_world_art(art));const auto* painting=art.painting("minecraft:pointer");assert(painting&&painting->width==4&&painting->height==4);
 const auto* small=art.painting("minecraft:alban");assert(small&&small->width==1&&small->height==1);
 for(unsigned direction=2;direction<=5;++direction){auto mesh=catalog.painting_mesh(*painting,direction,{0,1,6},{});assert(mesh.supported&&mesh.mesh.stats.quads==48&&mesh.mesh.vertices.size()==288);
  float x0=99,x1=-99,y0=99,y1=-99,z0=99,z1=-99;for(auto v:mesh.mesh.vertices){x0=std::min(x0,v.x);x1=std::max(x1,v.x);y0=std::min(y0,v.y);y1=std::max(y1,v.y);z0=std::min(z0,v.z);z1=std::max(z1,v.z);}
  assert(std::abs(y1-y0-4)<.001);if(direction<=3)assert(std::abs(x1-x0-4)<.001&&std::abs(z1-z0-.0625)<.001);else assert(std::abs(z1-z0-4)<.001&&std::abs(x1-x0-.0625)<.001);
 }
 assert(!catalog.painting_mesh(*small,1,{0,1,6},{}).supported&&!catalog.painting_mesh(*small,2,{0,1,6},{},12).supported&&!art.painting("custom:alban"));
 auto orb=catalog.experience_orb_mesh(3,{0,1,3},{},140);assert(orb.supported&&orb.mesh.vertices.size()==6);assert(!catalog.experience_orb_mesh(16,{0,1,3},{},140).supported);
 std::ifstream in(argv[1],std::ios::binary);std::string b((std::istreambuf_iterator<char>(in)),{});std::istringstream bad(b+"X",std::ios::binary);assert(!art.load(bad,779)&&art.paintings()==51);
 assert(!catalog.attach_world_art(art));puts("Actual 51 owned painting variants and orb sprites, native atlas geometry/four orientations/caps PASS");
}
