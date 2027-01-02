#include "actor_metadata.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <memory>
using namespace mc;
static bool color_diff(const ActorSkinMesh& a,const ActorSkinMesh& b){if(a.mesh.vertices.size()!=b.mesh.vertices.size())return false;
 for(size_t n=0;n<a.mesh.vertices.size();++n){const auto& x=a.mesh.vertices[n];const auto& y=b.mesh.vertices[n];if(x.r!=y.r||x.g!=y.g||x.b!=y.b)return true;}return false;}
int main(int argc,char** argv){
 assert(argc==2);ActorSkinCatalog catalog;std::ifstream in(argv[1],std::ios::binary);
 std::string bytes((std::istreambuf_iterator<char>(in)),{});std::istringstream parser(bytes,std::ios::binary);
 assert(bytes.substr(0,4)=="VAE2"&&catalog.load(parser,779)&&catalog.models()>=64&&catalog.equipment()==30);
 EntitySurvival779 state;ActorSkinInput actor;actor.exact_name="minecraft:player";actor.default_adult_scale_verified=true;actor.survival=&state;
 auto base=catalog.build(actor,{});
 state.equipment_known=1<<5;state.equipment[5].item=1091;state.equipment[5].count=1;auto leather=catalog.build(actor,{});
 assert(leather.supported&&leather.equipment_drawn==1&&leather.mesh.vertices.size()==base.mesh.vertices.size()+72);
 actor.armor_dye_known=1<<5;actor.armor_dye[5]=0xff0000;auto red=catalog.build(actor,{});
 assert(red.supported&&color_diff(leather,red));
 actor.armor_dye_known=0;state.equipment[5].item=1024;auto turtle=catalog.build(actor,{});
 assert(turtle.supported&&turtle.equipment_drawn==1&&turtle.mesh.vertices.size()==base.mesh.vertices.size()+36);
 state.equipment_known=1<<4;state.equipment[4].item=997;state.equipment[4].count=1;auto wings=catalog.build(actor,{});
 assert(wings.supported&&wings.equipment_drawn==1&&wings.mesh.vertices.size()==base.mesh.vertices.size()+72);
 state.visual.pose_known=true;state.visual.pose=1;auto flying=catalog.build(actor,{});assert(flying.supported&&flying.equipment_drawn==1);
 // Practical proof6 exposed a disappearing full-leather player with a
 // layered skin: 432 base+outer vertices plus both armor layers and hands
 // exceed the previous per-actor 1024 limit. Preserve the entire avatar.
 auto skin=std::make_unique<PlayerSkinPixels>();skin->height=64;skin->rgba.fill(255);
 assert(catalog.install_skin(0,*skin,true));actor.skin_slot=0;state.visual.pose=0;
 state.equipment_known=0x3c;for(unsigned slot=2;slot<=5;++slot){state.equipment[slot].item=1096-slot;state.equipment[slot].count=1;}
 catalog.begin_items();ModTexturePixels pixels{};pixels.fill(255);
 actor.main_hand_tile=catalog.item_tile(1,pixels,true);actor.off_hand_tile=catalog.item_tile(2,pixels,false);
 actor.main_hand_block=true;
 auto whole=catalog.build(actor,{});assert(whole.supported&&whole.equipment_drawn==6&&whole.mesh.vertices.size()>1024&&whole.mesh.vertices.size()<=ActorSkinCatalog::actor_vertex_budget);
 assert(!catalog.build(actor,{},1024).supported);
 struct Known {bool dyed_color_present;uint32_t dyed_color;};uint32_t tint=0;
 assert(observed_item_dye(Known{true,0x1256ab},tint,0)&&tint==0x1256ab);
 assert(!observed_item_dye(Known{false,0},tint,0));assert(!observed_item_dye(Known{true,0x1000000},tint,0));
 struct Old{};assert(!observed_item_dye(Old{},tint,0));
 // Reject malformed gear flags transactionally, retaining previous catalog.
 size_t at=12;for(unsigned i=0;i<uint8_t(bytes[8]);i++){at+=1+uint8_t(bytes[at]);assert(at+4<=bytes.size());auto count=uint8_t(bytes[at+3]);at+=4+size_t(count)*23;}
 assert(at+7<bytes.size());bytes[at+6]=char(255);std::istringstream bad(bytes,std::ios::binary);
 assert(!catalog.load(bad,779)&&catalog.equipment()==30);
 puts("VAE2 actual layered leather/default+observed tint, turtle helmet, folded/flying elytra and malformed-gear rejection PASS");
}
