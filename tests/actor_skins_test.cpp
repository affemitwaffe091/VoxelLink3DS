#include "actor_skins.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <set>
#include <cmath>
using namespace mc;
int main(int argc,char** argv){
 assert(argc==2||argc==3);ActorSkinCatalog catalog;std::ifstream in(argv[1],std::ios::binary);assert(catalog.load(in,779)&&catalog.models()==4&&catalog.equipment()==24);
 if(argc==3){std::ifstream oracle(argv[2],std::ios::binary);unsigned lo=oracle.get(),hi=oracle.get();AtlasRect rect;assert(catalog.atlas().find(lo|(hi<<8),rect));std::array<uint8_t,1024> expected{};assert(oracle.read(reinterpret_cast<char*>(expected.data()),expected.size()));
 for(unsigned y=0;y<16;y++)for(unsigned x=0;x<16;x++)for(unsigned c=0;c<4;c++)assert(catalog.atlas().pixels()[((rect.y+y)*catalog.atlas().side()+rect.x+x)*4+c]==expected[(y*16+x)*4+c]);
 puts("actual original player head front crop 1024 RGBA bytes exact");}
 EntitySurvival779 meta{};meta.visual.pose_known=true;meta.visual.pose=0;
 ActorSkinInput input{};input.default_adult_scale_verified=true;input.survival=&meta;
 for(auto name:{"minecraft:player","minecraft:zombie","minecraft:skeleton","minecraft:creeper"}){
  input.exact_name=name;auto mesh=catalog.build(input,{});
  assert(mesh.supported&&mesh.mesh.stats.complete&&mesh.mesh.vertices.size()==216&&mesh.mesh.stats.quads==36);
  for(size_t i=0;i<mesh.mesh.vertices.size();i+=6){
   std::set<std::pair<float,float>> corners;
   for(size_t j=0;j<6;j++){auto v=mesh.mesh.vertices[i+j];assert(std::abs(v.x)<2&&v.y>=0&&v.y<3&&std::abs(v.z)<2&&v.u>=0&&v.u<=1&&v.v>=0&&v.v<=1);corners.emplace(v.u,v.v);}
   assert(corners.size()==4);
  }
  input.moving=true;input.walk_phase=1.1f;auto walking=catalog.build(input,{});assert(walking.supported&&walking.mesh.vertices.size()==mesh.mesh.vertices.size());bool changed=false;for(size_t i=0;i<mesh.mesh.vertices.size();i++)changed|=mesh.mesh.vertices[i].z!=walking.mesh.vertices[i].z;assert(changed);input.moving=false;
  auto limited=catalog.build(input,{},200);assert(!limited.supported&&limited.mesh.vertices.empty());
 }
 input.exact_name="minecraft:player";auto standing=catalog.build(input,{});meta.visual.pose=5;auto crouch=catalog.build(input,{});assert(crouch.supported&&crouch.pose_approximate);
 float sy=0,cy=0;for(auto v:standing.mesh.vertices)sy=std::max(sy,v.y);for(auto v:crouch.mesh.vertices)cy=std::max(cy,v.y);assert(std::abs(sy-1.8f)<.001f&&std::abs(cy-1.5f)<.001f);
 for(unsigned pose=1;pose<=7;++pose){meta.visual.pose=pose;auto posed=catalog.build(input,{});assert(posed.supported&&posed.pose_approximate&&posed.mesh.vertices.size()==216);for(auto v:posed.mesh.vertices)assert(std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z));}
 meta.visual.pose=9;assert(!catalog.build(input,{}).supported);meta.visual.pose=0;
 meta.visual.flags_known=true;meta.visual.flags=0x20;auto invisible=catalog.build(input,{});assert(invisible.supported&&invisible.hidden&&invisible.mesh.vertices.empty());meta.visual.flags=0;
 input.head_pitch=45;input.attack=.8;input.hurt=.5;auto action=catalog.build(input,{});assert(action.supported&&action.mesh.vertices.size()==216);assert(action.mesh.vertices[0].z!=standing.mesh.vertices[0].z&&action.mesh.vertices[0].r>action.mesh.vertices[0].g);input.head_pitch=input.attack=input.hurt=0;
 ModTexturePixels icon{};for(size_t i=0;i<icon.size();i+=4){icon[i]=220;icon[i+1]=111;icon[i+2]=20;icon[i+3]=255;}
 catalog.begin_items();const auto slot=catalog.item_tile(1,icon,false);assert(slot>=0);
 const auto revision=catalog.revision();assert(catalog.item_tile(1,icon,false)==slot&&catalog.revision()==revision);
 input.main_hand_tile=slot;auto held=catalog.build(input,{});assert(held.supported&&held.equipment_drawn==1&&held.mesh.vertices.size()==252);input.main_hand_tile=-1;
 ActorItemInput drop;drop.tile=slot;drop.count=32;drop.yaw=90;drop.bob=.02f;auto dropped=catalog.item_mesh(drop,{});
 assert(dropped.supported&&dropped.mesh.vertices.size()==18);
 drop.block=true;assert(catalog.item_mesh(drop,{}).mesh.vertices.size()==108);assert(!catalog.item_mesh(drop,{},32).supported);
 drop.block=false;drop.projectile=drop.crossed=true;drop.count=1;
 assert(catalog.item_mesh(drop,{}).mesh.vertices.size()==12);
 drop.tile=-1;assert(!catalog.item_mesh(drop,{}).supported);
 ActorViewInput hand;hand.tile=slot;hand.moving=true;hand.phase=1.5;
 auto view=catalog.viewmodel(hand);assert(view.supported&&view.mesh.vertices.size()==42);
 hand.swing=.9;auto swing=catalog.viewmodel(hand);assert(swing.supported&&swing.mesh.vertices[0].y!=view.mesh.vertices[0].y);
 hand.offhand_tile=slot;hand.offhand_block=true;
 auto both=catalog.viewmodel(hand);assert(both.supported&&both.mesh.vertices.size()==114);
 assert(!catalog.viewmodel(hand,12).supported);


 for(unsigned i=2;i<=ActorSkinCatalog::item_slots;++i)assert(catalog.item_tile(i,icon,false)>=0);
 assert(catalog.item_tile(99,icon,false)<0);catalog.begin_items();assert(catalog.item_tile(99,icon,false)>=0);
 auto rev=catalog.revision();catalog.begin_items();
 meta.equipment_known=1<<5;meta.equipment[5].item=1103;meta.equipment[5].count=1;auto equipped=catalog.build(input,{});assert(equipped.supported&&equipped.equipment_drawn==1&&equipped.mesh.vertices.size()==252);
 meta.equipment[5].item=0xffffffffu;auto unknown=catalog.build(input,{});assert(unknown.supported&&unknown.equipment_held==1&&unknown.mesh.vertices.size()==216);
 input.default_adult_scale_verified=false;assert(!catalog.build(input,{}).supported);input.allow_visual_default=true;auto visual_default=catalog.build(input,{});assert(visual_default.supported&&visual_default.pose_approximate);input.allow_visual_default=false;input.default_adult_scale_verified=true;input.exact_name="example:unknown";assert(!catalog.build(input,{}).supported);
 // Independent synthetic skin proves exact face cropping, separate atlas
 // slots, wide/slim models, overlays and legacy mirrors.
 PlayerSkinPixels custom{};custom.height=64;
 for(unsigned y=0;y<64;y++)for(unsigned x=0;x<64;x++){auto* p=custom.rgba.data()+(y*64+x)*4;p[0]=x;p[1]=y;p[2]=199;p[3]=255;}
 assert(catalog.install_skin(0,custom,false)&&catalog.skin_available(0)&&catalog.revision()==rev+1);
 input.exact_name="minecraft:player";input.skin_slot=0;meta.equipment_known=0;
 auto custom_mesh=catalog.build(input,{});assert(custom_mesh.supported&&custom_mesh.mesh.vertices.size()==432);
 auto r0=custom_mesh.mesh.vertices[0];auto old=standing.mesh.vertices[0];assert(r0.u!=old.u||r0.v!=old.v);
 AtlasRect head;assert(catalog.atlas().find(250+4,head));
 auto pixel=(head.y*catalog.atlas().side()+head.x)*4;assert(catalog.atlas().pixels()[pixel]==8&&catalog.atlas().pixels()[pixel+1]==8);
 assert(catalog.install_skin(1,custom,true));input.skin_slot=1;auto slim=catalog.build(input,{});assert(slim.supported&&slim.mesh.vertices.size()==432);
 custom.height=32;assert(catalog.install_skin(2,custom,false));input.skin_slot=2;assert(catalog.build(input,{}).mesh.vertices.size()==252);
 std::istringstream malformed("VAE1");assert(!catalog.load(malformed,779)&&catalog.models()==4);
 printf("actual owner 4 species, 24 armor IDs, 6-part UV corners, walking, crouch, known helmet and unsupported/overflow held PASS\n");
}
