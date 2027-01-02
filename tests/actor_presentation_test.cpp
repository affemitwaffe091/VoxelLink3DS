#include "actor_presentation.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
using namespace mc;
int main(int argc,char** argv){
 assert(argc==2);ActorSkinCatalog catalog;std::ifstream in(argv[1],std::ios::binary);assert(catalog.load(in,779));
 ClientSession session;Gameplay game;ModRegistry registry;LocalVisualTypes local;
 assert(registry.replace_ordered("minecraft:entity_type",{"minecraft:player","minecraft:cow","minecraft:unknown","minecraft:fishing_bobber"}));
 EntityState e;e.id=23;e.type=1;e.position={0,0,4};e.on_ground=true;assert(game.upsert_entity(e,true));
 e.id=24;e.position={0,0,50};assert(game.upsert_entity(e,true));
 e.id=25;e.type=2;e.position={0,0,3};assert(game.upsert_entity(e,true));
 std::map<PlayerUuid779,int> skins;PlayerUuid779 uuid{};ActorPresentationBuilder builder;
 auto frame=builder.build(session,registry,game,local,nullptr,catalog,skins,uuid,false,{}, {0,0,1},1000,false,true,false);
 assert(frame.ids.size()==1&&frame.ids.front()==23&&!frame.world.vertices.empty()&&frame.viewmodel_ready&&!frame.hand.mesh.vertices.empty());
 assert(!frame.local&&!frame.custom&&frame.world.vertices.size()<=4096);
 game.remove_entity(23);builder.reset();
 auto empty=builder.build(session,registry,game,local,nullptr,catalog,skins,uuid,false,{}, {0,0,1},1100,false,false,false);
 assert(empty.ids.empty()&&empty.world.vertices.empty()&&!empty.viewmodel_ready);
 for(int i=0;i<20;++i){e.id=100+i;e.type=3;e.position={double(i%5)-2.,0,4.+i/5.};assert(game.upsert_entity(e,true));}
 auto crowd=builder.build(session,registry,game,local,nullptr,catalog,skins,uuid,true,{}, {0,0,1},1300,true,false,false);
 assert(crowd.local&&crowd.ids.size()>12&&crowd.world.vertices.size()<=4096);
 puts("Extracted actor frame builder neutral fixture: near known actor, distant/unknown refusal, native viewmodel, reset PASS");
}
