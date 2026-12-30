#include "gameplay_controls.hpp"
#include <algorithm>
namespace mc {
namespace {
bool same_block(BlockHit a,BlockHit b){return a.hit&&b.hit&&a.state==b.state&&a.block.x==b.block.x&&a.block.y==b.block.y&&a.block.z==b.block.z;}
}
int GameplayControls::inventory_slot(int x,int y){
    // 9x4 player slots: main inventory row 9..35 then hotbar 36..44.
    if(x<7||x>=313||y<30||y>=166)return -1;
    return 9+(y-30)/34*9+(x-7)/34;
}
int GameplayControls::crafting_input_slot(int x,int y){
    if(x<8||x>=72||y<0||y>=28)return -1;
    return 1+y/14*2+(x-8)/32;
}
ControlResult GameplayControls::update(Gameplay&g,const WorldQuery&w,double elapsed,const ControlFrame&in){
    ControlResult out{};
    if(g.dead()){
        inventory_=false;mining_={};held_mining_ticks_=0;was_mining_=in.mine_held;blocked_until_release_=in.mine_held;
        out.dead=true;if(in.respawn_pressed&&!g.request_respawn())out.action_failed=true;
        return out;
    }
    if(!g.ready()){
        reset();return out;
    }
    if(!previously_ready_){previously_ready_=true;blocked_until_release_=in.mine_held;}
    if(in.inventory_toggle)inventory_=!inventory_;
    if(g.container_id()!=shown_container_){shown_container_=g.container_id();container_page_=0;}
    if(g.container_id()>0){
        inventory_=true;
        if(g.slot_count()&&container_page_>(g.slot_count()-1)/36)container_page_=(g.slot_count()-1)/36;
    }
    if(in.close_pressed){
        if(g.container_id()>0&&!g.request_close_container())out.action_failed=true;
        else inventory_=false;
    }
    out.inventory=inventory_;
    out.ticks=g.update(elapsed,inventory_?Input{}:in.move,w);
    out.aim=g.target(w);
    const bool may_mine=in.mine_held&&!inventory_;
    if(!in.mine_held)blocked_until_release_=false;
    if(mining_.hit&&(!may_mine||!same_block(mining_,out.aim))){
        // If authoritative world changed, the prior target is gone; don't send
        // a late cancel against replaced state. For a still-present block, cancel.
        BlockCell current=w.block?w.block(w.context,mining_.block.x,mining_.block.y,mining_.block.z):BlockCell{};
        if(current.loaded&&current.state==mining_.state&&!g.dig(EventKind::dig_cancel,mining_))out.action_failed=true;
        mining_={};held_mining_ticks_=0;blocked_until_release_=in.mine_held;
    }
    bool began=false;
    if(may_mine&&!was_mining_&&!blocked_until_release_&&out.aim.hit){
        if(g.dig(EventKind::dig_start,out.aim)){mining_=out.aim;held_mining_ticks_=0;began=true;}
        else out.action_failed=true;
    }
    // Held input mines a block through known unmodified bare-hand rules only.
    // No action is generated for unknown tools, unverified status/effects, or
    // disconnected/unloaded targets. Explicit finish remains available.
    uint32_t required=0;ItemStack selected{};bool projected=false;
    if(mining_.hit&&may_mine&&bare_hand_enabled_&&mining_ticks_&&g.player().on_ground&&!g.player().in_water&&!g.player().climbing&&
       g.hotbar_item(size_t(g.selected_slot()),selected,projected)&&!projected&&selected.complete&&selected.count==0)
        required=mining_ticks_(mining_context_,mining_.state);
    if(!required||required>12000){held_mining_ticks_=0;required=0;}
    else if(!began)held_mining_ticks_=std::min(required,held_mining_ticks_+out.ticks);
    if(required)out.mining_progress=double(held_mining_ticks_)/required;
    const bool held_complete=required&&held_mining_ticks_>=required;
    if((in.finish_pressed||held_complete)&&mining_.hit&&same_block(mining_,out.aim)&&may_mine){
        if(g.dig(EventKind::dig_finish,mining_)){mining_={};held_mining_ticks_=0;blocked_until_release_=true;}
        else out.action_failed=true;
    }
    if(!inventory_&&in.use_pressed&&out.aim.hit&&!g.use_block(out.aim))out.action_failed=true;
    if(!inventory_&&in.use_item_pressed&&!g.use_item())out.action_failed=true;
    if(in.release_item_pressed&&!g.release_item())out.action_failed=true;
    if(!inventory_&&in.interact_pressed&&!g.interact_entity(in.attack_entity_id,in.interact_offset,in.interact_secondary))out.action_failed=true;
    if(!inventory_&&in.attack_pressed&&!g.attack_entity(in.attack_entity_id))out.action_failed=true;
    if(!inventory_&&in.punch_pressed&&!g.punch())out.action_failed=true;
    if(!inventory_&&in.drop_pressed&&!g.drop_selected(in.drop_stack))out.action_failed=true;
    if(in.touch_pressed&&in.touch_x>=0&&in.touch_x<320&&in.touch_y>=0&&in.touch_y<240){
        if(inventory_){
            int slot=crafting_input_slot(in.touch_x,in.touch_y);
            if(slot<0&&in.touch_x>=88&&in.touch_x<136&&in.touch_y>=0&&in.touch_y<28)slot=0;
            if(slot<0)slot=inventory_slot(in.touch_x,in.touch_y);
            if(g.container_id()==0&&slot>=0&&!g.request_click(slot,in.secondary_click?1:0,0))out.action_failed=true;
            else if(g.ordinary_container()&&in.touch_x>=7&&in.touch_x<313&&in.touch_y>=30&&in.touch_y<166){
                size_t remote=container_page_*36+size_t((in.touch_y-30)/34*9+(in.touch_x-7)/34);
                if(remote<g.slot_count()&&!g.request_click(int32_t(remote),in.secondary_click?1:0,0))out.action_failed=true;
            }else if(g.container_id()>0&&in.touch_y>=184&&in.touch_y<216){
                if(in.touch_x<80&&container_page_>0)--container_page_;
                else if(in.touch_x>=240&&g.slot_count()&&(container_page_+1)*36<g.slot_count())++container_page_;
            }
        }else if(in.touch_y>=180){
            int slot=std::min(8,in.touch_x/36);
            if(slot!=g.selected_slot()&&!g.select_slot(slot))out.action_failed=true;
        }
    }
    was_mining_=in.mine_held;
    out.mining=mining_.hit;return out;
}
}
