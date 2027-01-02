#include "armor_trim_visuals.hpp"
#include "actor_skins.hpp"
#include <cassert>
#include <fstream>
#include <memory>
#include <cstdio>
using namespace mc;
int main(int argc,char** argv){
 assert(argc==3);ArmorTrimCatalog actual;std::ifstream input(argv[1],std::ios::binary);assert(actual.load(input,779));
 ActorSkinCatalog actors;std::ifstream vae(argv[2],std::ios::binary);assert(actors.load(vae,779));actors.begin_items();
 auto skin=std::make_unique<PlayerSkinPixels>();skin->height=64;skin->rgba.fill(255);assert(actors.install_skin(0,*skin,true));
 EntitySurvival779 gear;gear.equipment_known=0x3c;ActorSkinInput model;model.exact_name="minecraft:player";model.default_adult_scale_verified=true;model.skin_slot=0;model.survival=&gear;
 const char* names[]={"","","minecraft:leather_boots","minecraft:leather_leggings","minecraft:leather_chestplate","minecraft:leather_helmet"};
 for(unsigned slot=2;slot<=5;++slot){auto& item=gear.equipment[slot];item.item=1096-slot;item.count=1;assert(actors.bind_trim(actual,"minecraft:silence","minecraft:gold",names[slot],item.item,slot,model.armor_trims[slot]));}
 auto adorned=actors.build(model,{});assert(adorned.supported&&adorned.mesh.vertices.size()<=ActorSkinCatalog::actor_vertex_budget&&adorned.equipment_drawn==4);
 const auto masks=model.armor_trims;model.armor_trims={};auto plain=actors.build(model,{});assert(plain.supported&&adorned.mesh.vertices.size()==plain.mesh.vertices.size()+9*36);
 const auto rev=actors.revision();actors.begin_items();for(unsigned slot=2;slot<=5;++slot)assert(actors.bind_trim(actual,"minecraft:silence","minecraft:gold",names[slot],gear.equipment[slot].item,slot,model.armor_trims[slot]));assert(actors.revision()==rev&&actors.build(model,{}).mesh.vertices.size()==adorned.mesh.vertices.size());
 actors.begin_items();model.armor_trims=masks;assert(actors.build(model,{}).mesh.vertices.size()==plain.mesh.vertices.size()); // stale slot refs fail closed
 puts("Actual owner trim atlas resident cache, full layered skin+armor and optional trim retirement PASS");
}
