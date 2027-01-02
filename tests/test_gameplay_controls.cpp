#include "gameplay_controls.hpp"
#include "gamepad.hpp"
#include <cassert>
#include <cstdio>
#include <vector>
#include <algorithm>
using namespace mc;
struct Fixture { bool wall=true; std::vector<EventKind> events; bool second_wall=false; };
BlockCell block(void* ctx,int32_t,int32_t y,int32_t z){
    if(y==0||(((static_cast<Fixture*>(ctx)->wall&&z==3)||(static_cast<Fixture*>(ctx)->second_wall&&z==4))&&y>=1&&y<4))return {1,true,true,true};
    return {0,true,false,false};
}
bool emit(void* ctx,const GameplayEvent&e){static_cast<Fixture*>(ctx)->events.push_back(e.kind);return true;}
int main(){
    Fixture f;WorldQuery w{&f,block};Gameplay g;GameplayControls c;ControlFrame in;
    g.set_emitter(emit,&f);g.spawn({.5,1,.5});
    // Check both wrap points and exactly one emitted event per step.
    for(bool left:{false,true}){
        for(int i=0;i<9;++i){
            int slot=g.selected_slot();
            assert(cycle_slot(slot,true,true)==slot&&cycle_slot(slot,false,false)==slot);
            int next=cycle_slot(slot,left,!left);
            assert(next==(slot+(left?8:1))%9);
            auto count=f.events.size();
            assert(g.select_slot(next)&&g.selected_slot()==next);
            assert(f.events.size()==count+1&&f.events.back()==EventKind::select_slot);
        }
        assert(g.selected_slot()==0);
    }
    {
        Gameplay aim;assert(aim.spawn({.5,1,.5}));
        int32_t id=-1;Vec3 offset{};
        assert(aim.upsert_entity({1,161,{.5,1,2.5}},true));
        assert(!aim.crosshair_entity(w,id,offset));
        aim.set_entity_bounds([](void*,const EntityState& e,Box& b){
            b={-.3,0,-.3,.3,1.8,.3};return e.type==161;
        });
        assert(aim.upsert_entity({2,161,{.5,1,1.5}},true));
        assert(aim.upsert_entity({3,161,{1.5,1,1}},true));
        assert(aim.crosshair_entity(w,id,offset)&&id==2&&offset.z<-.29);
        assert(aim.remove_entity(2)&&aim.remove_entity(1));
        assert(aim.upsert_entity({4,161,{.5,1,3.7}},true));
        assert(!aim.crosshair_entity(w,id,offset)); // occluded by wall
        f.wall=false;assert(aim.crosshair_entity(w,id,offset)&&id==4);
        f.wall=true;
        WorldQuery unknown{};unknown.block=[](void*,int32_t,int32_t,int32_t){return BlockCell{};};
        assert(!aim.crosshair_entity(unknown,id,offset));
    }
    {
        Fixture right;WorldQuery world{&right,block};Gameplay client;
        client.set_emitter(emit,&right);assert(client.spawn({.5,1,.5}));
        ItemStack compass{1175,1,false};compass.unknown_removed=true;
        assert(client.server_player_inventory_slot(36,compass));
        assert(client.target(world).hit);
        auto click=use_selected(client,world,false,true);
        assert(click.accepted&&click.route==UseRoute::item&&right.events.back()==EventKind::use_item&&!client.item_use_pending());
        assert(use_selected(client,world,false,true).accepted&&right.events.size()==2);
        assert(client.server_player_inventory_slot(36,{2,1,true}));
        click=use_selected(client,world,false,true);
        assert(click.accepted&&click.route==UseRoute::block&&right.events.back()==EventKind::use_block);
        assert(use_selected(client,world,true,true).route==UseRoute::block);
        assert(!use_selected(client,world,false,true,1).accepted);
        assert(client.server_player_inventory_slot(45,{2,1,true}));
        assert(use_selected(client,world,true,true,1).accepted&&right.events.back()==EventKind::use_block);
        assert(client.upsert_entity({31,161,{.5,1,1.5}},true));
        client.set_entity_bounds([](void*,const EntityState&,Box& b){b={-.3,0,-.3,.3,1.8,.3};return true;});
        click=use_selected(client,world,false,true);
        assert(click.accepted&&click.route==UseRoute::entity&&right.events.back()==EventKind::interact_entity);
        assert(client.open_container(2,0,45,9));
        size_t before=right.events.size();
        assert(!use_selected(client,world,false,true).accepted&&right.events.size()==before);
    }
    {
        Fixture right;WorldQuery world{&right,block};Gameplay client;client.set_emitter(emit,&right);assert(client.spawn({.5,1,.5}));
        client.set_interaction_queries([](void*,uint32_t item)->int{return item==2?1:item==3?2:0;},[](void*,uint32_t)->int{return 0;});
        assert(client.server_player_inventory_slot(36,{2,5,true}));
        auto use=use_selected(client,world,false,true);
        assert(use.accepted&&use.route==UseRoute::item&&client.item_use_pending()&&client.release_item());
        client.set_interaction_queries([](void*,uint32_t item)->int{return item==2?1:0;},[](void*,uint32_t)->int{return 1;});
        assert(use_selected(client,world,false,true).route==UseRoute::block);
        assert(use_selected(client,world,true,true).route==UseRoute::item&&client.item_use_pending()&&client.release_item());
        assert(client.server_player_inventory_slot(45,{2,1,true}));
        assert(use_selected(client,world,true,true,1).route==UseRoute::item&&client.item_use_pending()&&client.release_item());
        assert(client.server_player_inventory_slot(36,{7,1,true}));right.wall=false;
        assert(use_selected(client,world,false,true).accepted&&!client.item_use_pending()); // no pointless release of instant item
        MovementTuning attack{};attack.attack_speed_known=true;attack.attack_speed=2;
        assert(client.set_movement_tuning(attack)&&client.attack_charge()==1);
        assert(client.punch()&&client.attack_charge()<.1);
        client.update(.25,{},world);assert(client.attack_charge()>.5&&client.attack_charge()<.6);
        client.update(.25,{},world);assert(client.attack_charge()==1);
        assert(client.set_movement_tuning({})&&client.attack_charge()<0);
    }
    puts("PASS held-use routing for passive/interactive targeting, explicit offhand, instant no-release and attack cooldown");
    puts("PASS direct right-click routing: decorated selector, repeated use, block, entity, open-menu guard");
    puts("PASS 18 slot events, both wrap directions, crosshair range, walls and unknown cells");
    c.update(g,w,0,in);in.mine_held=true;
    assert(c.update(g,w,.05,in).mining&&f.events.back()==EventKind::dig_start);
    size_t before=f.events.size();for(int i=0;i<20;++i)c.update(g,w,0,in);
    assert(f.events.size()==before); // no automatic finish
    in.finish_pressed=true;assert(!c.update(g,w,0,in).mining&&f.events.back()==EventKind::dig_finish);
    in.finish_pressed=false;assert(!c.update(g,w,0,in).mining);
    in.mine_held=false;c.update(g,w,0,in);in.mine_held=true;assert(c.update(g,w,0,in).mining);
    in.mine_held=false;assert(!c.update(g,w,0,in).mining&&f.events.back()==EventKind::dig_cancel);
    in.use_pressed=true;c.update(g,w,0,in);assert(f.events.back()==EventKind::use_block);
    in.use_pressed=false;in.touch_pressed=true;in.touch_x=100;in.touch_y=200;c.update(g,w,0,in);
    assert(g.selected_slot()==2&&f.events.back()==EventKind::select_slot);
    in.touch_pressed=false;in.inventory_toggle=true;in.move.forward=1;auto p=g.player().position;
    assert(c.update(g,w,.05,in).inventory&&g.player().position.z==p.z);
    assert(GameplayControls::inventory_slot(25,91)==9&&GameplayControls::inventory_slot(294,194)==44&&GameplayControls::inventory_slot(295,194)==-1);
    ItemStack slots[46]{};slots[9]={1,1,true};g.open_container(0,0,46);g.container_snapshot(0,0,slots,46);
    in.inventory_toggle=false;in.touch_pressed=true;in.touch_x=25;in.touch_y=91;assert(!c.update(g,w,0,in).action_failed&&f.events.back()==EventKind::click_slot);
    assert(g.slots()[9].count==0&&g.slot_predicted(9)&&g.cursor_predicted());
    ItemStack chest[90]{};assert(g.open_container(5,2,90)&&g.container_snapshot(5,2,chest,90));
    ControlFrame page{};page.touch_pressed=true;page.touch_x=300;page.touch_y=190;
    c.update(g,w,0,page);assert(c.container_page()==1);
    c.update(g,w,0,page);assert(c.container_page()==2);
    c.update(g,w,0,page);assert(c.container_page()==2);
    page.touch_x=10;c.update(g,w,0,page);assert(c.container_page()==1);
    assert(g.open_container(6,0,9));page.touch_pressed=false;c.update(g,w,0,page);assert(c.container_page()==0);
    g.reset();assert(!c.update(g,w,0,in).inventory);
    // Bound a verified held-input mining path. No packet without user hold;
    // unknown modifiers/default context or projected/nonempty selected stack
    // must not cause automatic completion.
    g.set_emitter(emit,&f);g.spawn({.5,1,.5});assert(g.server_player_inventory_slot(36,{}));
    in={};c.update(g,w,.05,in);assert(g.player().on_ground);
    auto mining_ticks=[](void*,uint32_t state)->uint32_t{return state==1?3:0;};
    c.set_bare_hand_mining(mining_ticks,nullptr,true,true);in.mine_held=true;
    auto r=c.update(g,w,.05,in);assert(r.mining&&r.mining_progress==0);
    r=c.update(g,w,.05,in);assert(r.mining&&r.mining_progress>0&&r.mining_progress<.5);
    r=c.update(g,w,.05,in);assert(r.mining&&r.mining_progress>.5);
    r=c.update(g,w,.05,in);assert(!r.mining&&f.events.back()==EventKind::dig_finish);
    // Held input must continue to newly-exposed genuine target, but never
    // restart the same unchanged block or invent world mutation on finish.
    auto starts=std::count(f.events.begin(),f.events.end(),EventKind::dig_start);
    for(int i=0;i<8;++i)assert(!c.update(g,w,.05,in).mining);
    assert(std::count(f.events.begin(),f.events.end(),EventKind::dig_start)==starts);
    f.wall=false;f.second_wall=true;
    for(int i=0;i<8;++i)c.update(g,w,.05,in);
    assert(std::count(f.events.begin(),f.events.end(),EventKind::dig_start)==starts+1);
    f.wall=true;f.second_wall=false;in.mine_held=false;c.update(g,w,.05,in);
    g.set_item_bare_hand_query([](void*,uint32_t item){return item==2;});
    assert(g.server_player_inventory_slot(36,{2,64,true}));
    assert(c.inspect_mining(g,g.target(w)).ticks==3); // held non-tool stack, actual bare-hand speed
    assert(g.server_player_inventory_slot(36,{}));
    c.set_bare_hand_mining(mining_ticks,nullptr,true,false);in.mine_held=true;
    for(int i=0;i<8;++i)assert(c.update(g,w,.05,in).mining);
    in.mine_held=false;assert(!c.update(g,w,.05,in).mining&&f.events.back()==EventKind::dig_cancel);
    in={};assert(!g.use_item()&&!g.release_item());
    assert(g.server_player_inventory_slot(36,{2,1,true}));
    in.use_item_pressed=true;assert(!c.update(g,w,0,in).action_failed&&f.events.back()==EventKind::use_item);
    assert(!g.use_item()&&g.item_use_hand()==0);g.server_health(18);in={};in.release_item_pressed=true;
    assert(!c.update(g,w,0,in).action_failed&&f.events.back()==EventKind::release_item&&!g.release_item()&&g.item_use_hand()==-1);
    assert(g.upsert_entity({31,1,{.5,1,1.5},0,0}));
    in={};in.interact_pressed=true;in.attack_entity_id=31;in.interact_offset={0,.5,0};
    assert(!c.update(g,w,0,in).action_failed&&f.events.back()==EventKind::interact_entity);
    in.interact_offset={0,5,0};assert(c.update(g,w,0,in).action_failed);
    assert(g.open_container(9,0,39,0,20));std::array<ItemStack,39> trade{};assert(g.container_snapshot(9,0,trade.data(),trade.size()));
    MerchantOffer offer;offer.base_a={2,1,true};offer.result={3,1,true};offer.max_uses=10;
    assert(g.set_merchant_offers(9,{offer,offer},{}));g.set_stack_limit_query([](void*,uint32_t)->uint32_t{return 64;});
    in={};in.touch_pressed=true;in.touch_x=300;in.touch_y=12;size_t events_before=f.events.size();
    c.update(g,w,0,in);assert(g.trade_browse_index()==1&&f.events.size()==events_before);
    in.touch_x=100;assert(!c.update(g,w,0,in).action_failed&&f.events.back()==EventKind::select_trade&&g.selected_trade()==1);
    g.reset();c.reset();g.set_emitter(emit,&f);assert(g.spawn({.5,1,.5}));
    MovementTuning cm{};cm.abilities_known=true;cm.creative=true;cm.may_fly=true;assert(g.set_movement_tuning(cm));
    in={};c.update(g,w,.05,in);starts=std::count(f.events.begin(),f.events.end(),EventKind::dig_start);
    auto finishes=std::count(f.events.begin(),f.events.end(),EventKind::dig_finish);
    in.mine_held=true;assert(!c.update(g,w,.05,in).mining&&f.events.back()==EventKind::dig_start);
    for(int i=0;i<8;++i)c.update(g,w,.05,in);
    assert(std::count(f.events.begin(),f.events.end(),EventKind::dig_start)==starts+1&&std::count(f.events.begin(),f.events.end(),EventKind::dig_finish)==finishes);
    f.wall=false;f.second_wall=true;for(int i=0;i<8;++i)c.update(g,w,.05,in);
    assert(std::count(f.events.begin(),f.events.end(),EventKind::dig_start)==starts+2&&std::count(f.events.begin(),f.events.end(),EventKind::dig_finish)==finishes);
    std::puts("PASS observed creative break START once per genuine changed block, no fabricated world change");
    std::puts("PASS explicit and verified held bare-hand mining, item use/release, entity interact, hotbar, inventory touch, local projection only");
}
