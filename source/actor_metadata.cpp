#include "actor_scale.hpp"
#include "actor_metadata.hpp"
#include <algorithm>
#include <cmath>
namespace mc {
HeldUsePose held_use_pose779(const ItemStack& item){
 if(item.count<=0||!item.hashable())return HeldUsePose::generic;
 struct Entry{uint32_t item;HeldUsePose pose;};
 static constexpr Entry rows[]={
 #include "item_use_pose_779.inc"
 };
 const auto* at=std::lower_bound(std::begin(rows),std::end(rows),item.item,[](const Entry& a,uint32_t b){return a.item<b;});
 return at!=std::end(rows)&&at->item==item.item?at->pose:HeldUsePose::generic;
}
int8_t observed_living_use_hand779(const EntitySurvival779* meta){
 if(!meta)return -1;
 const auto* flags=meta->scalar_metadata(8);
 return flags&&flags->serializer==0&&(flags->value&1)?int8_t((flags->value&2)?1:0):-1;
}

bool apply_actor_metadata(ActorSkinInput& input,const EntitySurvival779* meta,const ModRegistry& registry){
 if(!input.exact_name)return false;
 if(!meta)return true;
 const std::string_view type=input.exact_name;
 auto scalar=[&](uint8_t index,uint8_t serializer)->const EntityMetaScalar779*{
  auto* s=meta->scalar_metadata(index);return s&&s->serializer==serializer?s:nullptr;
 };
 const bool cow=type=="minecraft:cow",pig=type=="minecraft:pig",chicken=type=="minecraft:chicken",
            sheep=type=="minecraft:sheep",villager=type=="minecraft:villager",stand=type=="minecraft:armor_stand",
            wolf=type=="minecraft:wolf",cat=type=="minecraft:cat",fox=type=="minecraft:fox",rabbit=type=="minecraft:rabbit",
            horse=type=="minecraft:horse",bee=type=="minecraft:bee",squid=type=="minecraft:squid",slime=type=="minecraft:slime"||type=="minecraft:magma_cube";
 // All listed types have observed actual 26.4.x AgeableMob inheritance;
 // never decode a coincidentally numbered field on an unrelated entity.
 static constexpr std::string_view additional_ageable[]={"minecraft:goat","minecraft:turtle","minecraft:frog","minecraft:axolotl","minecraft:hoglin","minecraft:panda","minecraft:polar_bear","minecraft:sniffer","minecraft:armadillo","minecraft:mooshroom","minecraft:llama","minecraft:donkey","minecraft:mule","minecraft:camel","minecraft:happy_ghast","minecraft:ocelot","minecraft:nautilus","minecraft:parrot"};
 const bool ageable=cow||pig||chicken||sheep||villager||wolf||cat||fox||rabbit||horse||bee||squid||slime||std::find(std::begin(additional_ageable),std::end(additional_ageable),type)!=std::end(additional_ageable);
 if(ageable)if(auto* age=scalar(16,8)){
  input.baby_known=true;input.baby=age->value!=0;
 }
 if(cow||pig||chicken){
  const auto* v=cow?scalar(18,23):pig?scalar(19,28):scalar(18,30);
  const char* kind=cow?"minecraft:cow_variant":pig?"minecraft:pig_variant":"minecraft:chicken_variant";
  if(v){const auto* named=registry.find_id(kind,v->value);
   if(named&&named->name=="minecraft:cold")input.animal_variant=AnimalAppearance::cold;
   else if(named&&named->name=="minecraft:warm")input.animal_variant=AnimalAppearance::warm;
  }
 }
 if(sheep)if(auto* wool=scalar(18,0);wool&&!(wool->value&~31u)){
  input.sheep_wool_known=true;input.sheep_dye=uint8_t(wool->value&15u);input.sheared=bool(wool->value&16u);
 }
 if(wolf||cat){
  if(auto* flags=scalar(18,0)){input.tamed=bool(flags->value&4);if(flags->value&1)input.rest_pose=ActorRestPose::sitting;}
  if(auto* dye=wolf?scalar(21,1):scalar(23,1);dye&&dye->value<16){input.collar_known=true;input.collar_dye=uint8_t(dye->value);}
  if(cat){if(auto* lying=scalar(21,8);lying&&lying->value)input.rest_pose=ActorRestPose::lying;}
  if(const auto* v=wolf?scalar(23,25):scalar(20,21)){
   const auto* name=registry.find_id(wolf?"minecraft:wolf_variant":"minecraft:cat_variant",v->value);
   struct Variant{const char* key;const char* model;};
   static constexpr Variant wolves[]={{"minecraft:ashen","minecraft:wolf_ashen"},{"minecraft:black","minecraft:wolf_black"},{"minecraft:chestnut","minecraft:wolf_chestnut"},{"minecraft:rusty","minecraft:wolf_rusty"},{"minecraft:snowy","minecraft:wolf_snowy"},{"minecraft:spotted","minecraft:wolf_spotted"},{"minecraft:striped","minecraft:wolf_striped"},{"minecraft:woods","minecraft:wolf_woods"}};
   static constexpr Variant cats[]={{"minecraft:all_black","minecraft:cat_all_black"},{"minecraft:black","minecraft:cat_black"},{"minecraft:british_shorthair","minecraft:cat_british_shorthair"},{"minecraft:calico","minecraft:cat_calico"},{"minecraft:jellie","minecraft:cat_jellie"},{"minecraft:persian","minecraft:cat_persian"},{"minecraft:ragdoll","minecraft:cat_ragdoll"},{"minecraft:red","minecraft:cat_red"},{"minecraft:siamese","minecraft:cat_siamese"},{"minecraft:white","minecraft:cat_white"}};
   if(name){if(wolf){for(auto x:wolves)if(name->name==x.key)input.named_variant=x.model;}else for(auto x:cats)if(name->name==x.key)input.named_variant=x.model;}
  }
 }
 if(fox){
  if(auto* v=scalar(18,1);v&&v->value==1)input.named_variant="minecraft:fox_snow";
  if(auto* flags=scalar(19,0)){
   if(flags->value&(0x20|0x40))input.rest_pose=ActorRestPose::lying;
   else if(flags->value&0x01)input.rest_pose=ActorRestPose::sitting;
   else if(flags->value&0x04)input.rest_pose=ActorRestPose::crouching;
   else if(flags->value&0x10)input.rest_pose=ActorRestPose::pouncing;
  }
 }
 if(rabbit)if(auto* v=scalar(18,1)){
  static constexpr const char* variants[]={nullptr,"minecraft:rabbit_white","minecraft:rabbit_black","minecraft:rabbit_white_splotched","minecraft:rabbit_gold","minecraft:rabbit_salt"};
  if(v->value<6)input.named_variant=variants[v->value];else if(v->value==99)input.named_variant="minecraft:rabbit_caerbannog";
 }
 if(horse)if(auto* v=scalar(19,1);v&&(v->value&255)<7){
  static constexpr const char* variants[]={"minecraft:horse_white","minecraft:horse_creamy","minecraft:horse_chestnut",nullptr,"minecraft:horse_black","minecraft:horse_gray","minecraft:horse_darkbrown"};
  input.named_variant=variants[v->value&255]; // marking overlays separately unsupported
 }
 if(bee)if(auto* flags=scalar(18,0);flags&&(flags->value&8))input.named_variant="minecraft:bee_nectar";
 if(type=="minecraft:axolotl"){
  if(auto* v=scalar(18,1);v&&v->value<5){static constexpr const char* names[]={nullptr,"minecraft:axolotl_wild","minecraft:axolotl_gold","minecraft:axolotl_cyan","minecraft:axolotl_blue"};input.named_variant=names[v->value];}
  if(auto* dead=scalar(19,8);dead&&dead->value)input.rest_pose=ActorRestPose::lying;
 }
 if(type=="minecraft:mooshroom")if(auto* v=scalar(18,1);v&&v->value==1)input.named_variant="minecraft:mooshroom_brown";
 if(type=="minecraft:llama"||type=="minecraft:trader_llama")if(auto* v=scalar(21,1);v&&v->value<4){
  static constexpr const char* llama[]={nullptr,"minecraft:llama_white","minecraft:llama_brown","minecraft:llama_gray"};
  static constexpr const char* trader[]={"minecraft:trader_llama_creamy","minecraft:trader_llama_white",nullptr,"minecraft:trader_llama_gray"};
  input.named_variant=type=="minecraft:llama"?llama[v->value]:trader[v->value];
 }
 if(type=="minecraft:parrot")if(auto* v=scalar(20,1);v&&v->value<5){
  static constexpr const char* names[]={nullptr,"minecraft:parrot_blue","minecraft:parrot_green","minecraft:parrot_yellow_blue","minecraft:parrot_grey"};input.named_variant=names[v->value];
 }
 if(type=="minecraft:panda"){
  const auto* main=scalar(21,0);const auto* hidden=scalar(22,0);
  if(main&&main->value<7){unsigned gene=main->value;const bool recessive=gene==4||gene==5;
   if(recessive&&(!hidden||hidden->value!=gene))gene=0;
   static constexpr const char* names[]={nullptr,"minecraft:panda_lazy","minecraft:panda_worried","minecraft:panda_playful","minecraft:panda_brown","minecraft:panda_weak","minecraft:panda_aggressive"};input.named_variant=names[gene];
  }
  if(const auto* flags=scalar(23,0)){
   if(flags->value&4)input.rest_pose=ActorRestPose::rolling;
   else if(flags->value&16)input.rest_pose=ActorRestPose::on_back;
   else if(flags->value&8)input.rest_pose=ActorRestPose::sitting;
  }
 }
 if(type=="minecraft:copper_golem"){
  if(auto* weather=scalar(16,38);weather&&weather->value<4){
   static constexpr const char* names[]={nullptr,"minecraft:copper_golem_exposed","minecraft:copper_golem_weathered","minecraft:copper_golem_oxidized"};input.named_variant=names[weather->value];
  }
  if(auto* state=scalar(17,37);state&&state->value>0&&state->value<5)input.attack=.55f;
 }
 if(type=="minecraft:frog")if(auto* v=scalar(18,27)){
  const auto* name=registry.find_id("minecraft:frog_variant",v->value);
  if(name&&name->name=="minecraft:cold")input.named_variant="minecraft:frog_cold";
  else if(name&&name->name=="minecraft:warm")input.named_variant="minecraft:frog_warm";
 }
 if(type=="minecraft:zombie_nautilus")if(auto* v=scalar(21,32)){
  const auto* name=registry.find_id("minecraft:zombie_nautilus_variant",v->value);
  if(name&&name->name=="minecraft:warm")input.named_variant="minecraft:zombie_nautilus_coral";
 }
 if(type=="minecraft:snow_golem")if(auto* flags=scalar(16,0)){input.pumpkin_known=true;input.pumpkin=bool(flags->value&16);}
 if(stand){
  if(auto* flags=scalar(15,0)){input.armor_stand_flags_known=true;input.armor_stand_flags=uint8_t(flags->value);}
  for(unsigned i=0;i<6;i++)if(auto* pose=scalar(uint8_t(16+i),9)){
   if(std::all_of(pose->vector.begin(),pose->vector.end(),[](float v){return std::isfinite(v)&&std::abs(v)<36000.f;})){
    input.joint_mask|=uint8_t(1u<<i);input.joint_pose[i]=pose->vector;
   }
  }
 }
 double scale=1.;if(!actor_attribute_scale779(meta,scale))return false;input.scale_multiplier=float(scale);
 if(slime)if(auto* size=scalar(18,1)){
  // The actual observed size also scales the cube model. Refuse products
  // beyond the presentation bound rather than overflowing geometry.
  if(size->value<1||size->value>16||scale*size->value>actor_scale_max779)return false;
  input.scale_multiplier*=float(size->value);
 }
 return true;
}
bool item_frame_appearance(std::string_view type,const EntitySurvival779* meta,ItemFrameAppearance& out){
 if(!meta||(type!="minecraft:item_frame"&&type!="minecraft:glow_item_frame"))return false;
 const auto* direction=meta->scalar_metadata(8);
 uint32_t facing=UINT32_MAX;
 if(direction&&direction->serializer==12&&direction->value<=5)facing=direction->value;
 else if(meta->spawn_data_known&&meta->spawn_data>=0&&meta->spawn_data<=5)facing=uint32_t(meta->spawn_data);
 if(facing>5)return false;
 ItemFrameAppearance next;
 switch(facing){
 case 0:next.normal={0,-1,0};next.pitch=90;break;
 case 1:next.normal={0,1,0};next.pitch=-90;break;
 case 2:next.normal={0,0,-1};next.yaw=180;break;
 case 3:next.normal={0,0,1};break;
 case 4:next.normal={-1,0,0};next.yaw=-90;break;
 case 5:next.normal={1,0,0};next.yaw=90;break;
 }
 if(auto* rotation=meta->scalar_metadata(10);rotation&&rotation->serializer==1&&rotation->value<=7)next.roll=float(rotation->value*45);
 if(meta->item_metadata_known&&meta->item_metadata_index==9){next.item_known=true;next.item=meta->item_metadata;}
 out=std::move(next);return true;
}
bool item_frame_center779(Vec3 anchor,Vec3 normal,Vec3& center) noexcept{
 if(!std::isfinite(anchor.x)||!std::isfinite(anchor.y)||!std::isfinite(anchor.z)||!std::isfinite(normal.x)||!std::isfinite(normal.y)||!std::isfinite(normal.z)||std::abs(normal.x)+std::abs(normal.y)+std::abs(normal.z)!=1||!(std::abs(normal.x)==1||std::abs(normal.y)==1||std::abs(normal.z)==1))return false;
 // Exact matching entity attachment facts: spawn position is the lower
 // block corner; item frame AABB center is .46875 toward its support.
 center={anchor.x+.5-.46875*normal.x,anchor.y+.5-.46875*normal.y,anchor.z+.5-.46875*normal.z};return true;
}
namespace {
template<class Meta> auto spawn_direction(const Meta& m,uint32_t& direction,int)->decltype(m.spawn_data_known,m.spawn_data,bool()){
 if(!m.spawn_data_known||m.spawn_data<2||m.spawn_data>5)return false;
 direction=uint32_t(m.spawn_data);return true;
}
template<class Meta> bool spawn_direction(const Meta&,uint32_t&,long){return false;}
}
bool painting_appearance779(const EntitySurvival779* meta,PaintingAppearance& out){
 if(!meta)return false;
 const auto* variant=meta->scalar_metadata(9);
 if(!variant||variant->serializer!=34)return false;
 PaintingAppearance next;next.variant=variant->value;
 if(const auto* facing=meta->scalar_metadata(8);facing&&facing->serializer==12&&facing->value>=2&&facing->value<=5)next.direction=facing->value;
 else if(!spawn_direction(*meta,next.direction,0))return false;
 out=next;return true;
}
bool painting_center779(Vec3 anchor,unsigned direction,unsigned width,unsigned height,Vec3& center)noexcept{
 if(direction<2||direction>5||!width||width>4||!height||height>4||!std::isfinite(anchor.x)||!std::isfinite(anchor.y)||!std::isfinite(anchor.z))return false;
 // Exact matching-version attached BlockPos lower-corner witness. The
 // counterclockwise horizontal facing offset equals the face right axis.
 const Vec3 normal=direction==2?Vec3{0,0,-1}:direction==3?Vec3{0,0,1}:direction==4?Vec3{-1,0,0}:Vec3{1,0,0};
 const double side=width%2?0.:.5;
 center={anchor.x+.5-.46875*normal.x+side*normal.z,anchor.y+.5+(height%2?0.:.5),anchor.z+.5-.46875*normal.z-side*normal.x};return true;
}
unsigned experience_orb_sprite779(const EntitySurvival779* meta)noexcept{
 if(!meta)return 0;
 const auto* value=meta->scalar_metadata(8);if(!value||value->serializer!=1||value->value>0x7fffffffu)return 0;
 // Exact threshold facts from matching local 26.4.1 getIcon witness.
 static constexpr uint32_t minimum[]={3,7,17,37,73,149,307,617,1237,2477};
 return unsigned(std::upper_bound(std::begin(minimum),std::end(minimum),value->value)-std::begin(minimum));
}

namespace {
template<class Meta> auto falling_state(const Meta& m,BlockState& out,int)->decltype(m.spawn_block_state_known,m.spawn_block_state,bool()){
 if(!m.spawn_block_state_known)return false;
 out=m.spawn_block_state;return true;
}
template<class Meta> bool falling_state(const Meta&,BlockState&,long){return false;}
template<class Scalar> auto display_rotation(const Scalar& m,std::array<double,4>& out,int)->decltype(m.quaternion,bool()){
 for(unsigned i=0;i<4;++i)out[i]=m.quaternion[i];
 return true;
}
template<class Scalar> bool display_rotation(const Scalar&,std::array<double,4>&,long){return false;}
}
bool falling_block_state779(const EntitySurvival779* meta,BlockState& out){return meta&&falling_state(*meta,out,0);}
bool display_transform779(const EntitySurvival779* meta,const EntityState& entity,Vec3 camera,ActorTransform& out){
 if(!meta)return false;
 ActorTransform next;next.position=entity.visual_position;next.yaw=entity.visual_yaw;next.pitch=entity.visual_pitch;
 auto vector=[&](unsigned index,Vec3& v){if(const auto* field=meta->scalar_metadata(uint8_t(index))){if(field->serializer!=39)return false;v={field->vector[0],field->vector[1],field->vector[2]};}return true;};
 auto quat=[&](unsigned index,std::array<double,4>& q){if(const auto* field=meta->scalar_metadata(uint8_t(index)))return field->serializer==40&&display_rotation(*field,q,0);return true;};
 if(!vector(11,next.translation)||!vector(12,next.scale)||!quat(13,next.left)||!quat(14,next.right))return false;
 if(const auto* billboard=meta->scalar_metadata(15)){
  if(billboard->serializer!=0||billboard->value>3)return false;
  if(billboard->value){const double dx=camera.x-next.position.x,dy=camera.y-next.position.y,dz=camera.z-next.position.z,h=std::sqrt(dx*dx+dz*dz);
   if(!std::isfinite(h)||h<.001||!std::isfinite(dy))return false;
   constexpr double degrees=180./3.14159265358979323846;
   if(billboard->value==1||billboard->value==3)next.yaw=std::atan2(-dx,dz)*degrees;
   if(billboard->value==2||billboard->value==3)next.pitch=-std::atan2(dy,h)*degrees;
  }
 }
 out=next;return true;
}
bool observed_display_brightness779(const EntitySurvival779* meta,TexturedMesh& mesh){
 if(!meta)return false;
 const auto* field=meta->scalar_metadata(16);if(!field||field->serializer!=1||(field->value&~0x00f000f0u))return false;
 const float light=.12f+.88f*float(std::max((field->value>>4)&15u,(field->value>>20)&15u))/15.f;
 for(auto& v:mesh.vertices){v.r*=light;v.g*=light;v.b*=light;}
 return true;
}

}
