#include "block_actor_visuals.hpp"
#include <cassert>
#include <fstream>
#include <cstdio>
#include <cmath>
using namespace mc;
int main(int argc,char** argv){
 assert(argc==3);FullVanillaMaterials materials;std::ifstream vft(argv[1],std::ios::binary);assert(materials.load(vft,779));ActorSkinCatalog actors;std::ifstream vae(argv[2],std::ios::binary);assert(actors.load(vae,779));BlockActorVisuals visual;actors.begin_items();ActorTransform t;t.position={1000000,2,1000000};t.centered=true;Vec3 camera={1000000,0,1000000};
 auto stone=visual.build(1,materials,actors,t,camera);assert(stone.supported&&stone.mesh.vertices.size()==36&&stone.mesh.stats.opaque_vertices==36);for(auto p:stone.mesh.vertices){assert(p.x>=-.501&&p.x<=.501&&p.y>=2&&p.y<=3&&p.z>=-.501&&p.z<=.501&&p.u>=0&&p.u<=1&&p.v>=0&&p.v<=1);}
 auto stairs=visual.build(5474,materials,actors,t,camera);assert(stairs.supported&&stairs.mesh.vertices.size()>36);auto glass=visual.build(9193,materials,actors,t,camera);assert(glass.supported&&glass.mesh.stats.opaque_vertices==0);auto fence=visual.build(9079,materials,actors,t,camera);assert(fence.supported);auto torch=visual.build(4926,materials,actors,t,camera);assert(torch.supported);
 const auto revision=actors.revision();actors.begin_items();assert(visual.build(1,materials,actors,t,camera).supported&&actors.revision()==revision);
 ActorTransform x;x.position={2,0,0};x.translation={1,2,3};x.scale={2,1,1};x.left={0,0,std::sqrt(.5),std::sqrt(.5)};TexturedMesh test;test.vertices.push_back({1,0,0,1,1,1,1,0,0});assert(transform_actor_mesh(test,x,{}));auto p=test.vertices.front();assert(std::abs(p.x-3)<.001f&&std::abs(p.y-4)<.001f&&std::abs(p.z-3)<.001f);
 x.scale.x=100;auto prior=test.vertices.front();assert(!transform_actor_mesh(test,x,{})&&test.vertices.front().x==prior.x);assert(!visual.build(0,materials,actors,t,camera).supported&&!visual.build(0xffffffffu,materials,actors,t,camera).supported);
 puts("Actual stone/stairs/stained glass/fence/torch isolated model geometry, shared native actor atlas, large-world translation, quaternion transform and guarded refusal PASS");
}
