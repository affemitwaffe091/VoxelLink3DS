#include "gameplay_wire.hpp"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <algorithm>
using namespace mc;
static void dbl(Bytes& b,double x){uint64_t w;std::memcpy(&w,&x,8);for(int i=7;i>=0;--i)b.push_back(uint8_t(w>>(i*8)));}
int main(){
    Bytes event{0xff,0xff,0xfb,0xc0,0x00,0x01,0x7f,0xc0,1,3,0xf5,1};
    BlockEvent779 be;assert(decode_block_event779(event,be)&&be.pos.x==-17&&be.pos.y==-64&&be.pos.z==23&&be.action==1&&be.value==3&&be.block_type==245);
    for(size_t n=0;n<event.size();++n)assert(!decode_block_event779(Bytes(event.begin(),event.begin()+n),be)&&be.block_type==245);
    event.push_back(0);assert(!decode_block_event779(event,be)&&be.block_type==245);
    Gameplay g;GameplayWire779 wire;using W=GameplayWireResult;
    wire.set_local_entity_id(1);assert(g.upsert_entity({2,74,{1,2,3},0,0}));
    Bytes cow{33};cow.insert(cow.end(),16,0);put_var(cow,30);dbl(cow,1);dbl(cow,2);dbl(cow,3);cow.insert(cow.end(),{0,0,0,0,0});
    assert(wire.apply(1,cow,g)==W::handled);auto entity=*std::find_if(g.entities().begin(),g.entities().end(),[](const auto& e){return e.id==33;});
    Box bounds;assert(!wire.verified_entity_bounds(entity,true,bounds));
    assert(wire.apply(102,{33,16,8,1,6,20,0,9,3,0x41,0x20,0,0,255},g)==W::handled);
    assert(!wire.verified_entity_bounds(entity,true,bounds)); // await observed attributes
    assert(wire.apply(135,{33,0},g)==W::handled&&wire.verified_entity_bounds(entity,true,bounds));
    assert(std::abs(bounds.max_y-.7)<1e-6&&!wire.verified_entity_bounds(entity,false,bounds));
    Bytes scaling{33,1,30};dbl(scaling,2);scaling.push_back(0);
    assert(wire.apply(135,scaling,g)==W::handled&&wire.verified_entity_bounds(entity,true,bounds)&&std::abs(bounds.max_y-1.4)<1e-6);
    assert(wire.apply(102,{33,23,127,255},g)==W::unsupported&&!wire.verified_entity_bounds(entity,true,bounds));
    assert(g.remove_entity(33)); // isolate existing tests

    assert(wire.apply(66,{5,0x3d,0x4c,0xcc,0xcd,0x3d,0xcc,0xcc,0xcd},g)==W::handled);
    assert(wire.abilities().known&&wire.abilities().invulnerable&&wire.abilities().can_fly&&!wire.abilities().flying);
    assert(wire.apply(66,{16},g)==W::malformed&&wire.abilities().known);
    assert(wire.apply(86,{2,64},g)==W::handled&&g.entities()[0].head_yaw==90);
    assert(wire.apply(102,{2,0,0,2,1,1,44,6,20,5,255},g)==W::handled);
    assert(wire.survival(2)->visual.pose_known&&wire.survival(2)->visual.pose==5&&wire.survival(2)->visual.flags==2&&wire.survival(2)->visual.air==44);
    assert(wire.apply(102,{2,6,20,0,9,16,255},g)==W::unsupported&&wire.survival(2)->visual.pose==5);
    assert(wire.apply(102,{2,6,20,0,6,20,1,255},g)==W::malformed&&wire.survival(2)->visual.pose==5);

    Bytes itemmeta{2,8,7,3,5,0,0,2,6,1,8,0,4,'N','a','m','e',3,8,1,255};
    assert(wire.apply(102,itemmeta,g)==W::handled);
    assert(wire.survival(2)->item_metadata_known&&wire.survival(2)->item_metadata.item==5&&wire.survival(2)->item_metadata.count==3);
    assert(wire.survival(2)->custom_name_known&&wire.survival(2)->custom_name=="Name"&&wire.survival(2)->custom_name_visible);
    itemmeta.pop_back();assert(wire.apply(102,itemmeta,g)==W::malformed&&wire.survival(2)->item_metadata.count==3);
    Bytes frame_meta{2,8,12,2,9,7,1,6,0,0,10,1,3,255};
    assert(wire.apply(102,frame_meta,g)==W::handled&&wire.survival(2)->item_metadata_index==9&&wire.survival(2)->item_metadata.item==6);
    assert(wire.survival(2)->scalar_metadata(10)->serializer==1&&wire.survival(2)->scalar_metadata(10)->value==3);
    Bytes variant_meta{2,16,8,1,18,23,2,17,8,0,10,17,1,28,0xff,0x33,0x22,0x11,255};
    assert(wire.apply(102,variant_meta,g)==W::handled&&wire.survival(2)->scalar_metadata(16)->value==1);
    assert(wire.survival(2)->scalar_metadata(18)->serializer==23&&wire.survival(2)->scalar_metadata(18)->value==2);
    Bytes owner_meta{2,19,13,1};owner_meta.insert(owner_meta.end(),16,0x42);owner_meta.insert(owner_meta.end(),{18,0,5,255});
    assert(wire.apply(102,owner_meta,g)==W::handled&&wire.survival(2)->scalar_metadata(18)->value==5&&wire.survival(2)->scalar_metadata(19)->value==1);
    // Empty partial profile: either-right, absent name/uuid, no properties,
    // absent body/cape/elytra/model resource patch. Remaining scalar parses.
    Bytes profile_meta{2,23,41,0,0,0,0,0,0,0,0,16,8,0,255};
    assert(wire.apply(102,profile_meta,g)==W::handled&&wire.survival(2)->scalar_metadata(16)->value==0);

    assert(wire.apply(3,{2,0},g,2000)==W::handled&&wire.survival(2)->animation_at==2000);
    assert(wire.apply(44,{2,0,0,0,0},g,2200)==W::handled&&wire.survival(2)->hurt_animation_at==2200&&wire.survival(2)->animation_at==2000);
    assert(wire.apply(26,{1,4,3,0,0},g)==W::handled&&wire.survival(1)->damage.cause==2&&wire.survival(1)->damage.direct==-1);
    assert(wire.apply(136,{1,3,2,100,7},g)==W::handled&&wire.survival(1)->effects.at(3).duration==100);
    Bytes e{1,4,0};put_var(e,UINT32_MAX);e.push_back(8);assert(wire.apply(136,e,g)==W::handled&&wire.survival(1)->effects.at(4).duration==-1);
    assert(wire.apply(80,{1,3},g)==W::handled&&!wire.survival(1)->effects.count(3));
    assert(wire.apply(105,{2,128,1,5,0,0,5,0},g)==W::handled);
    assert(wire.survival(2)->equipment_known==33&&wire.survival(2)->equipment[0].item==5);
    assert(wire.apply(105,{2,128,0,0,0},g)==W::malformed&&wire.survival(2)->equipment[0].item==5);
    Bytes a{1,1,4};dbl(a,20);a.push_back(1);put_string(a,"neutral:modifier",192);dbl(a,2);a.push_back(0);
    assert(wire.apply(135,a,g)==W::handled&&wire.survival(1)->attributes.at(4).base==20&&wire.survival(1)->attributes.at(4).modifiers[0].amount==2);
    a.pop_back();assert(wire.apply(135,a,g)==W::malformed&&wire.survival(1)->attributes.at(4).base==20);
    assert(wire.apply(136,{99,3,0,1,0},g)==W::ignored&&!wire.survival(99));
    assert(wire.apply(35,{0,0,0,2,47},g)==W::handled&&wire.survival(2)->equipment_known==32);
    assert(g.spawn({.5,1,.5}));
    Bytes localmotion{1,0xf9,0x3f,0xbf,0xfe,0xbf,0xfe};
    assert(wire.apply(104,localmotion,g)==W::handled&&std::abs(g.player().velocity.x-.125)<.001);
    assert(wire.apply(2,localmotion,g)==W::handled&&std::abs(g.player().velocity.x-.25)<.001);
    g.set_emitter([](void*,const GameplayEvent&){return true;});
    assert(wire.apply(110,{2,1,1},g)==W::handled&&g.player().riding&&g.vehicle_id()==2&&wire.vehicle_of(1)==2);
    assert(wire.apply(110,{1,1,2},g)==W::unsupported&&g.vehicle_id()==2); // ancestry cycle
    assert(wire.apply(103,{0,0,0,2,0,0,0,4},g)==W::handled&&wire.leash_holder(2)==4);
    Bytes vehicle;dbl(vehicle,2);dbl(vehicle,3);dbl(vehicle,4);vehicle.insert(vehicle.end(),8,0);
    assert(wire.apply(59,vehicle,g)==W::handled&&g.entities()[0].position.x==2);
    assert(wire.apply(110,{77,1,1},g)==W::handled&&g.vehicle_id()==77&&wire.vehicle_of(1)==77&&!wire.passengers(2));
    assert(wire.apply(110,{2,0},g)==W::handled&&g.vehicle_id()==77); // unrelated update doesn't dismount
    assert(wire.apply(110,{77,0},g)==W::handled&&g.vehicle_id()==-1&&!g.player().riding);
    assert(g.use_item(0,true)&&g.release_item());
    assert(g.server_player_inventory_slot(36,{7,2,true})&&g.use_item()&&g.item_use_pending());
    assert(wire.apply(35,{0,0,0,2,9},g)==W::ignored&&g.item_use_pending());
    assert(wire.apply(35,{0,0,0,1,9},g)==W::handled&&!g.item_use_pending()&&g.item_use_completions()==1);
    ItemStack selected;bool projected=false;assert(g.hotbar_item(0,selected,projected)&&selected.count==2&&!projected); // completion does not mutate count
    assert(wire.apply(35,{0,0,0,1,9},g)==W::ignored&&g.item_use_completions()==1);
    assert(g.use_item()&&g.release_item()&&!g.item_use_pending());
    ItemStack damaged{8,1,false};damaged.component_flags=4;damaged.damage=2;
    assert(g.server_player_inventory_slot(36,damaged)&&g.use_item()&&g.release_item());
    damaged.unknown_removed=true;assert(g.server_player_inventory_slot(36,damaged)&&!g.use_item());
    assert(wire.apply(79,{1,2},g)==W::handled&&!wire.survival(2));
    assert(g.upsert_entity({3,161,{.5,1,3.8},0,0}));
    assert(wire.apply(102,{3,6,20,0,255},g)==W::handled);
    Bytes scale{3,1,30};dbl(scale,1);scale.push_back(0);assert(wire.apply(135,scale,g)==W::handled);
    Box box;const auto& avatar=g.entities().back();assert(!wire.verified_avatar_bounds(avatar,false,box));
    assert(wire.verified_avatar_bounds(avatar,true,box)&&box.min_x==-.3&&box.max_y==1.8);
    assert(!g.attack_entity(3));g.set_entity_bounds([](void* ctx,const EntityState& e,Box& b){return static_cast<GameplayWire779*>(ctx)->verified_avatar_bounds(e,true,b);},&wire);
    assert(g.attack_entity(3)); // explicit user target; no hit prediction
    assert(!g.interact_entity(3,{0,1.9,-.3}));
    assert(wire.apply(102,{3,6,20,5,255},g)==W::handled&&wire.verified_avatar_bounds(avatar,true,box)&&box.max_y==1.5);
    assert(wire.apply(102,{3,8,16,255},g)==W::unsupported&&!wire.verified_avatar_bounds(avatar,true,box));
    // A mixed-operation observed attribute, exact installed AttributeInstance
    // witness scaled down from 5.625 to a valid ordinary movement speed.
    Bytes speed{1,1,26};dbl(speed,.08);speed.push_back(3);
    put_string(speed,"neutral:a",192);dbl(speed,.04);speed.push_back(0);
    put_string(speed,"neutral:b",192);dbl(speed,.5);speed.push_back(1);
    put_string(speed,"neutral:c",192);dbl(speed,.25);speed.push_back(2);
    assert(wire.apply(135,speed,g)==W::handled);
    assert(wire.observed_movement(false).known==0);
    auto tune=wire.observed_movement(true);assert(tune.known==4&&std::abs(tune.speed-.225)<1e-12);
    assert(g.set_movement_tuning(tune)&&g.movement_tuning().speed==tune.speed);
    assert(wire.apply(80,{1,4},g)==W::handled);
    Bytes grav{1,3,18};dbl(grav,.04);grav.push_back(0);grav.push_back(19);dbl(grav,.5);grav.push_back(0);grav.push_back(33);dbl(grav,.65);grav.push_back(0);
    assert(wire.apply(135,grav,g)==W::handled);
    tune=wire.observed_movement(true);assert(tune.known==(1|2|4|16)&&tune.gravity==.04&&tune.jump==.5&&tune.step==.65);
    assert(wire.apply(66,{7,0x3d,0x4c,0xcc,0xcd,0x3d,0xcc,0xcc,0xcd},g)==W::handled&&wire.observed_movement(true).known==0);
    assert(wire.observed_movement(false,true,3).flying&&wire.observed_movement(false,true,3).spectator);
    assert(wire.apply(66,{5,0x3d,0x4c,0xcc,0xcd,0x3d,0xcc,0xcc,0xcd},g)==W::handled);
    assert(wire.apply(136,{1,24,1,100,0},g)==W::handled&&wire.apply(136,{1,27,0,100,0},g)==W::handled);
    tune=wire.observed_movement(true);assert(tune.levitation_level==2&&tune.slow_falling&&tune.known==(1|2|4|16));
    assert(wire.reset_dimension(3)&&wire.local_entity_id()==1&&!wire.survival(1)&&!wire.abilities().known);
    puts("PASS authoritative survival abilities/effect/attributes/equipment/damage/head metadata and lifecycle");
}
