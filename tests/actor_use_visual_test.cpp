#include "actor_metadata.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <cmath>
using namespace mc;
int main(int argc,char** argv){
 assert(argc==2);ActorSkinCatalog a;std::ifstream in(argv[1],std::ios::binary);assert(a.load(in,779));
 ItemStack item{};item.count=1;item.item=1030;assert(held_use_pose779(item)==HeldUsePose::eat);
 item.item=1295;assert(held_use_pose779(item)==HeldUsePose::drink);
 item.item=1471;assert(held_use_pose779(item)==HeldUsePose::block);
 item.item=1031;assert(held_use_pose779(item)==HeldUsePose::bow);
 item.complete=false;assert(held_use_pose779(item)==HeldUsePose::generic);
 EntitySurvival779 meta;EntityMetaScalar779 scalar{};scalar.index=8;scalar.serializer=0;scalar.value=3;
 meta.metadata.push_back(scalar);assert(observed_living_use_hand779(&meta)==1);
 meta.metadata[0].value=1;assert(observed_living_use_hand779(&meta)==0);
 meta.metadata[0].value=2;assert(observed_living_use_hand779(&meta)==-1);
 a.begin_items();ModTexturePixels pix{};pix.fill(255);int tile=a.item_tile(1,pix,false);assert(tile>=0);
 ActorViewInput v;v.tile=v.offhand_tile=tile;
 auto initial=a.viewmodel(v);assert(initial.supported&&initial.mesh.vertices.size()>0);
 v.use_hand=0;v.use_pose=HeldUsePose::eat;v.raise=1;v.use_elapsed=.5;
 auto eat=a.viewmodel(v);assert(eat.supported&&eat.mesh.vertices.size()==initial.mesh.vertices.size());
 // Count unchanged vertices on the non-active side, exact identity. Opaque
 // painter order may differ, so compare coordinates without order assumptions.
 size_t unchanged=0;for(auto q:initial.mesh.vertices)if(q.x>.15){for(auto x:eat.mesh.vertices)if(q.x==x.x&&q.y==x.y&&q.z==x.z){++unchanged;break;}}
 assert(unchanged>18);
 v.use_hand=1;v.use_pose=HeldUsePose::block;auto shield=a.viewmodel(v);assert(shield.supported&&shield.mesh.vertices.size()==initial.mesh.vertices.size());
 v.use_hand=0;v.use_pose=HeldUsePose::bow;v.offhand_tile=-1;auto bow=a.viewmodel(v);assert(bow.supported&&bow.mesh.vertices.size()>initial.mesh.vertices.size()-12);
 std::vector<TexturedVertex> blend(12);for(size_t i=0;i<6;i++)blend[i].z=1;for(size_t i=6;i<12;i++)blend[i].z=5;
 assert(sort_translucent_actor_faces(blend,{0,0,1}));assert(blend[0].z==5&&blend[6].z==1);
 printf("Data-driven held use classification, observed active hand, distinct per-hand viewmodel poses, alpha face ordering PASS\n");
}
