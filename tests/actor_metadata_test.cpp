#include "actor_metadata.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <cmath>
using namespace mc;
int main(int argc,char**argv){
 assert(argc==2);ActorSkinCatalog cat;std::ifstream in(argv[1],std::ios::binary);assert(cat.load(in,779)&&cat.models()==22);
 ModRegistry registry;assert(registry.replace_ordered("minecraft:cow_variant",{"minecraft:temperate","minecraft:warm","minecraft:cold"}));
 EntitySurvival779 meta;meta.metadata={{16,8,1},{18,23,2}};
 ActorSkinInput animal;animal.exact_name="minecraft:cow";animal.allow_visual_default=true;
 auto baseline=cat.build(animal,{});assert(baseline.supported);
 assert(apply_actor_metadata(animal,&meta,registry)&&animal.animal_variant==AnimalAppearance::cold&&animal.baby);
 auto baby=cat.build(animal,{});assert(baby.supported&&baby.mesh.vertices.size()==baseline.mesh.vertices.size());
 float high=0,low=0;for(auto v:baseline.mesh.vertices)high=std::max(high,v.y);for(auto v:baby.mesh.vertices)low=std::max(low,v.y);assert(low<high*.51f);
 assert(baseline.mesh.vertices.front().u!=baby.mesh.vertices.front().u||baseline.mesh.vertices.front().v!=baby.mesh.vertices.front().v);
 ActorSkinInput sheep;sheep.exact_name="minecraft:sheep";sheep.allow_visual_default=true;meta.metadata={{18,0,14}};
 assert(apply_actor_metadata(sheep,&meta,registry)&&sheep.sheep_dye==14&&!sheep.sheared);
 auto wool=cat.build(sheep,{});assert(wool.supported&&wool.mesh.vertices.size()==432);
 meta.metadata={{18,0,30}};assert(apply_actor_metadata(sheep,&meta,registry)&&sheep.sheared);
 assert(cat.build(sheep,{}).mesh.vertices.size()==216);
 ActorSkinInput stand;stand.exact_name="minecraft:armor_stand";stand.allow_visual_default=true;
 EntityMetaScalar779 joint; joint.index=18;joint.serializer=9;joint.vector={45,0,0};
 meta.metadata={{15,0,4},joint};assert(apply_actor_metadata(stand,&meta,registry)&&stand.joint_mask==4);
 auto posed=cat.build(stand,{});assert(posed.supported&&posed.mesh.vertices.size()==324);
 meta.metadata={{15,0,9}};stand={};stand.exact_name="minecraft:armor_stand";stand.allow_visual_default=true;
 assert(apply_actor_metadata(stand,&meta,registry)&&cat.build(stand,{}).mesh.vertices.size()==216);
 EntitySurvival779 frame;frame.metadata={{8,12,5},{10,1,3}};frame.item_metadata_known=true;frame.item_metadata_index=9;frame.item_metadata.item=1;frame.item_metadata.count=1;
 ItemFrameAppearance f;assert(item_frame_appearance("minecraft:item_frame",&frame,f)&&f.yaw==90&&f.roll==135&&f.item_known);
 frame.item_metadata_index=8;assert(item_frame_appearance("minecraft:item_frame",&frame,f)&&!f.item_known);
 assert(!item_frame_appearance("minecraft:cow",&frame,f));
 Vec3 framed_center;assert(item_frame_center779({10,20,30},{0,1,0},framed_center)&&framed_center.x==10.5&&framed_center.y==20.03125&&framed_center.z==30.5);assert(item_frame_center779({10,20,30},{0,0,-1},framed_center)&&framed_center.z==30.96875);assert(!item_frame_center779({10,20,30},{.5,.5,0},framed_center));

 puts("Observed exact type-bound temperature, baby scale, sheep dye/shear, armor stand flags/joints and frame direction/rotation metadata PASS");
}
