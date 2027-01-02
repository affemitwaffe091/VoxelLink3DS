#include "actor_metadata.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <cstring>
using namespace mc;
static ActorSkinInput actor(const char* type){ActorSkinInput a;a.exact_name=type;a.default_adult_scale_verified=true;return a;}
static bool differs(const ActorSkinMesh& a,const ActorSkinMesh& b){if(a.mesh.vertices.size()!=b.mesh.vertices.size())return true;for(size_t i=0;i<a.mesh.vertices.size();i++)if(a.mesh.vertices[i].u!=b.mesh.vertices[i].u||a.mesh.vertices[i].v!=b.mesh.vertices[i].v)return true;return false;}
int main(int argc,char** argv){
 assert(argc==2);ActorSkinCatalog catalog;std::ifstream in(argv[1],std::ios::binary);assert(catalog.load(in,779)&&catalog.models()>=64);
 ModRegistry registry;assert(registry.replace_ordered("minecraft:wolf_variant",{"minecraft:pale","minecraft:snowy"}));assert(registry.replace_ordered("minecraft:cat_variant",{"minecraft:tabby","minecraft:calico"}));
 EntitySurvival779 meta;ActorSkinInput wolf=actor("minecraft:wolf");auto base=catalog.build(wolf,{});
 meta.metadata={{23,25,1},{18,0,5},{21,1,14}};
 assert(apply_actor_metadata(wolf,&meta,registry)&&wolf.named_variant&&std::strcmp(wolf.named_variant,"minecraft:wolf_snowy")==0&&wolf.tamed&&wolf.collar_dye==14&&wolf.rest_pose==ActorRestPose::sitting);
 auto variant=catalog.build(wolf,{});assert(variant.supported&&variant.mesh.vertices.size()==base.mesh.vertices.size()+36&&differs(base,variant));
 auto cat=actor("minecraft:cat");meta.metadata={{20,21,1},{21,8,1},{18,0,4},{23,1,5}};
 assert(apply_actor_metadata(cat,&meta,registry)&&cat.named_variant&&std::strcmp(cat.named_variant,"minecraft:cat_calico")==0&&cat.rest_pose==ActorRestPose::lying);
 assert(catalog.build(cat,{}).supported);
 auto fox=actor("minecraft:fox");meta.metadata={{18,1,1},{19,0,0x20}};
 assert(apply_actor_metadata(fox,&meta,registry)&&std::strcmp(fox.named_variant,"minecraft:fox_snow")==0&&fox.rest_pose==ActorRestPose::lying);
 assert(differs(catalog.build(actor("minecraft:fox"),{}),catalog.build(fox,{})));
 auto rabbit=actor("minecraft:rabbit");meta.metadata={{18,1,99},{16,8,1}};
 assert(apply_actor_metadata(rabbit,&meta,registry)&&rabbit.baby&&std::strcmp(rabbit.named_variant,"minecraft:rabbit_caerbannog")==0);
 auto horse=actor("minecraft:horse");meta.metadata={{19,1,0x204}};
 assert(apply_actor_metadata(horse,&meta,registry)&&std::strcmp(horse.named_variant,"minecraft:horse_black")==0);
 auto bee=actor("minecraft:bee");meta.metadata={{18,0,8}};
 assert(apply_actor_metadata(bee,&meta,registry)&&std::strcmp(bee.named_variant,"minecraft:bee_nectar")==0);
 auto snow=actor("minecraft:snow_golem");meta.metadata={{16,0,0}};auto pumpkin=catalog.build(snow,{});
 assert(apply_actor_metadata(snow,&meta,registry)&&snow.pumpkin_known&&!snow.pumpkin);
 assert(catalog.build(snow,{}).mesh.vertices.size()+36==pumpkin.mesh.vertices.size());
 auto slime=actor("minecraft:slime");meta.metadata={{18,1,4}};
 assert(apply_actor_metadata(slime,&meta,registry)&&slime.scale_multiplier==4);
 assert(catalog.build(slime,{}).supported);
 auto huge=actor("minecraft:slime");meta.metadata={{18,1,9}};assert(apply_actor_metadata(huge,&meta,registry)&&huge.scale_multiplier==9&&catalog.build(huge,{}).supported);
 meta.metadata={{18,1,17}};assert(!apply_actor_metadata(huge,&meta,registry));
 auto squid=actor("minecraft:squid");meta.metadata={{16,8,1}};assert(apply_actor_metadata(squid,&meta,registry)&&squid.baby);
 if(catalog.models()>=190){
  auto ax=actor("minecraft:axolotl");meta.metadata={{18,1,4},{19,8,1},{16,8,1}};assert(apply_actor_metadata(ax,&meta,registry)&&ax.baby&&ax.rest_pose==ActorRestPose::lying&&std::strcmp(ax.named_variant,"minecraft:axolotl_blue")==0);assert(differs(catalog.build(actor("minecraft:axolotl"),{}),catalog.build(ax,{})));
  auto mushroom=actor("minecraft:mooshroom");meta.metadata={{18,1,1}};assert(apply_actor_metadata(mushroom,&meta,registry)&&std::strcmp(mushroom.named_variant,"minecraft:mooshroom_brown")==0&&differs(catalog.build(actor("minecraft:mooshroom"),{}),catalog.build(mushroom,{})));
  auto llama=actor("minecraft:trader_llama");meta.metadata={{21,1,0}};assert(apply_actor_metadata(llama,&meta,registry)&&std::strcmp(llama.named_variant,"minecraft:trader_llama_creamy")==0&&differs(catalog.build(actor("minecraft:trader_llama"),{}),catalog.build(llama,{})));
  auto parrot=actor("minecraft:parrot");meta.metadata={{20,1,4}};assert(apply_actor_metadata(parrot,&meta,registry)&&std::strcmp(parrot.named_variant,"minecraft:parrot_grey")==0&&differs(catalog.build(actor("minecraft:parrot"),{}),catalog.build(parrot,{})));
  auto panda=actor("minecraft:panda");meta.metadata={{21,0,4},{22,0,4},{23,0,16}};assert(apply_actor_metadata(panda,&meta,registry)&&std::strcmp(panda.named_variant,"minecraft:panda_brown")==0&&panda.rest_pose==ActorRestPose::on_back);assert(differs(catalog.build(actor("minecraft:panda"),{}),catalog.build(panda,{})));
  panda=actor("minecraft:panda");meta.metadata={{21,0,4},{22,0,0}};assert(apply_actor_metadata(panda,&meta,registry)&&!panda.named_variant);
  auto golem=actor("minecraft:copper_golem");meta.metadata={{16,38,3},{17,37,2}};assert(apply_actor_metadata(golem,&meta,registry)&&std::strcmp(golem.named_variant,"minecraft:copper_golem_oxidized")==0&&golem.attack>0&&differs(catalog.build(actor("minecraft:copper_golem"),{}),catalog.build(golem,{})));
  assert(registry.replace_ordered("minecraft:frog_variant",{"minecraft:temperate","minecraft:warm"}));assert(registry.replace_ordered("minecraft:zombie_nautilus_variant",{"minecraft:warm","minecraft:temperate"}));
  auto frog=actor("minecraft:frog");meta.metadata={{18,27,1}};assert(apply_actor_metadata(frog,&meta,registry)&&std::strcmp(frog.named_variant,"minecraft:frog_warm")==0&&differs(catalog.build(actor("minecraft:frog"),{}),catalog.build(frog,{})));
  auto nautilus=actor("minecraft:zombie_nautilus");meta.metadata={{21,32,0}};assert(apply_actor_metadata(nautilus,&meta,registry)&&std::strcmp(nautilus.named_variant,"minecraft:zombie_nautilus_coral")==0&&differs(catalog.build(actor("minecraft:zombie_nautilus"),{}),catalog.build(nautilus,{})));
  auto magma=actor("minecraft:magma_cube");meta.metadata={{18,1,3}};assert(apply_actor_metadata(magma,&meta,registry)&&magma.scale_multiplier==3);
  auto camel=actor("minecraft:camel");meta.metadata={{16,8,1}};assert(apply_actor_metadata(camel,&meta,registry)&&camel.baby);
  auto wrong=actor("minecraft:creeper");assert(apply_actor_metadata(wrong,&meta,registry)&&!wrong.baby_known);
 }
 PaintingAppearance painting;meta.metadata={{8,12,5},{9,34,17}};assert(painting_appearance779(&meta,painting)&&painting.direction==5&&painting.variant==17);meta.metadata={{8,12,1},{9,34,17}};assert(!painting_appearance779(&meta,painting));
 Vec3 center;assert(painting_center779({10,20,30},3,4,2,center)&&center.x==11&&center.y==21&&center.z==30.03125);assert(painting_center779({10,20,30},2,1,1,center)&&center.x==10.5&&center.y==20.5&&center.z==30.96875);assert(painting_center779({10,20,30},5,2,1,center)&&center.x==10.03125&&center.y==20.5&&center.z==30);
 const uint32_t values[]={0,2,3,6,7,16,17,36,37,72,73,148,149,306,307,616,617,1236,1237,2476,2477,99999};
 const unsigned sprites[]={0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10};for(unsigned i=0;i<std::size(values);++i){meta.metadata={{8,1,values[i]}};assert(experience_orb_sprite779(&meta)==sprites[i]);}
 EntityState display;display.visual_position={2,3,4};display.visual_yaw=0;ActorTransform transform;
 meta.metadata={{15,0,3}};assert(display_transform779(&meta,display,{2,3,8},transform)&&std::abs(transform.yaw)<.001&&std::abs(transform.pitch)<.001&&transform.scale.x==1);
 meta.metadata={{15,0,9}};assert(!display_transform779(&meta,display,{2,3,8},transform));
 EntityMetaScalar779 translation;translation.index=11;translation.serializer=39;translation.vector={1,2,3};meta.metadata={translation};assert(display_transform779(&meta,display,{},transform)&&transform.translation.y==2);
 TexturedMesh lit;lit.vertices.push_back({0,0,0,1,1,1,1,0,0});meta.metadata={{16,1,0x00500000}};assert(observed_display_brightness779(&meta,lit));assert(lit.vertices[0].r>.4&&lit.vertices[0].r<.42);meta.metadata={{16,1,UINT32_MAX}};assert(!observed_display_brightness779(&meta,lit));
 puts("Bounded actor catalog: observed wolf/cat/fox/rabbit/horse/nectar variants, collars/rest, pumpkin and slime size PASS");
}
