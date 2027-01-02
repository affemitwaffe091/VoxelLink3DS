#include "actor_skins.hpp"
#include "map_visuals.hpp"
#include <cassert>
#include <fstream>
#include <memory>
#include <cstdio>
#include <cmath>
using namespace mc;
int main(int argc,char** argv){assert(argc==2);ActorSkinCatalog actors;std::ifstream vae(argv[1],std::ios::binary);assert(actors.load(vae,779));auto skin=std::make_unique<PlayerSkinPixels>();skin->height=64;skin->rgba.fill(255);assert(actors.install_skin(0,*skin,true));auto map=std::make_unique<MapVisualPixels>();auto colors=std::make_unique<std::array<uint8_t,map_visual_pixels>>();colors->fill(6);std::bitset<map_visual_pixels> known;for(size_t i=0;i<8192;++i)known.set(i);build_map_visual779(*colors,known,*map);assert(actors.bind_map(0,1,2,3,*map)&&actors.map_cached(0,1,2,3)&&!actors.map_cached(0,1,3,3));
 ActorViewInput view;view.skin_slot=0;view.map_ready=true;view.map_hand=0;view.map_two_handed=true;auto mesh=actors.viewmodel(view);assert(mesh.supported&&mesh.mesh.vertices.size()>384&&mesh.mesh.vertices.size()<=ActorSkinCatalog::viewmodel_vertex_budget&&mesh.mesh.stats.quads>=64);for(auto p:mesh.mesh.vertices)assert(p.z>.1&&p.z<2&&p.u>=0&&p.u<=1&&p.v>=0&&p.v<=1);
 auto rev=actors.revision();assert(actors.bind_map(0,2,2,3,*map)&&actors.revision()==rev);(*colors)[0]=18;build_map_visual779(*colors,known,*map);assert(actors.bind_map(0,3,2,3,*map)&&actors.revision()>rev);
 auto remote=std::make_unique<MapVisualPixels>(*map);remote->rgba[0]=255;assert(actors.bind_map(1,2,2,3,*remote,nullptr,1)&&actors.map_cached(1,2,2,3,1)&&actors.map_cached(0,3,2,3));ActorItemInput frame;frame.position={3,4,5};frame.size=1;frame.yaw=90;frame.roll=90;auto mounted=actors.framed_map_mesh(frame,{},384);assert(mounted.supported&&mounted.mesh.vertices.size()==384);for(const auto& v:mounted.mesh.vertices){assert(std::abs(v.x-3)<.001f&&v.y>=3.499f&&v.y<=4.501f&&v.z>=4.499f&&v.z<=5.501f);}assert(!actors.framed_map_mesh(frame,{},383).supported);view.map_hand=1;view.map_two_handed=false;assert(actors.viewmodel(view).supported);view.map_ready=false;assert(actors.viewmodel(view).mesh.vertices.size()<384);
 puts("Actual owner native skin + held map 64 tiles, map revision/connection guard and partial known data, bounded viewmodel PASS");}
