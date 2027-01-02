#include "gameplay_controls.hpp"
#include "inventory_layout.hpp"
#include <algorithm>
namespace mc {
namespace {
bool same_block(BlockHit a,BlockHit b){return a.hit&&b.hit&&a.state==b.state&&a.block.x==b.block.x&&a.block.y==b.block.y&&a.block.z==b.block.z;}
}
UseResult use_selected(Gameplay& g,const WorldQuery& w,bool sneak,bool server_decides,int32_t hand){
    if(!g.ready()||g.dead()||g.container_id()>0||(hand!=0&&hand!=1))return {};
    ItemStack item{};
    if(hand==1&&(!g.action_offhand_item(item)||!item.count))return {};
    int32_t entity=-1;Vec3 offset{};
    if(g.crosshair_entity(w,entity,offset))return {UseRoute::entity,g.interact_entity(entity,offset,sneak,hand)};
    const bool known=hand==1?g.action_offhand_item(item):g.action_hotbar_item(size_t(g.selected_slot()),item);
    const auto hit=g.target(w);
    const bool selector=server_decides&&known&&item.count&&instant_selector_item(item.item);
    // Secondary-use movement flag is sent separately. Sneaking with a block
    // target still uses that face (e.g. placement against chests).
    const int use_class=known?g.item_interaction_class(item):-1;
    const bool held_air=use_class>=0&&(use_class&1)&&!(use_class&2)&&
        (sneak||(hit.hit&&g.block_interaction_class(hit.state)==0));
    if(hit.hit&&!selector&&!held_air)return {UseRoute::block,g.use_block(hit,hand)};
    return {UseRoute::item,g.use_item(hand,server_decides)};
}
int GameplayControls::inventory_slot(int x,int y){
    const int slot=player_hit_slot(x,y);return slot>=9&&slot<=44?slot:-1;
}
int GameplayControls::crafting_input_slot(int x,int y){
    const int slot=player_hit_slot(x,y);return slot>=1&&slot<=4?slot:-1;
}
MiningTiming GameplayControls::inspect_mining(const Gameplay& g,const BlockHit& aim)const{
    using B=MiningTimingBlocker;
    if(!g.ready()||g.dead())return {B::not_ready,0,0};
    if(inventory_||g.container_id()>0)return {B::inventory_open,0,0};
    if(!aim.hit)return {B::no_target,0,0};
    const bool dynamic=dynamic_ticks_&&dynamic_enabled_&&g.movement_tuning().mining_known;
    if(!dynamic&&!g.player().on_ground)return {B::not_grounded,0,0};
    if(!dynamic&&g.player().in_water)return {B::in_water,0,0};
    if(g.player().in_lava||g.player().flying||g.player().riding)return {B::unverified_context,0,0};
    if(!dynamic&&g.player().climbing)return {B::climbing,0,0};
    if(!g.player().fluid_contact_known||(dynamic&&!g.player().eye_fluid_known))return {B::unverified_context,0,0};
    ItemStack selected;bool projected=false;
    if(!g.hotbar_item(size_t(g.selected_slot()),selected,projected))return {B::unknown_slot,0,0};
    if(projected&&!g.action_hotbar_item(size_t(g.selected_slot()),selected))return {B::projected_slot,0,selected.item};
    const bool bare=!selected.count||g.item_bare_hand_equivalent(selected);
    if(!(selected.complete||selected.only_damage_patch()||(dynamic&&selected.hashable()))||selected.count<0||(!bare&&selected.count>1)||
       (!selected.count&&!selected.complete))return {B::unsupported_stack,0,selected.item};
    uint32_t ticks=0;
    if(dynamic){ticks=dynamic_ticks_(dynamic_context_,aim.state,selected,bare,g.movement_tuning(),g.player().on_ground,g.player().eye_in_water);}
    else if(bare){
        if(!mining_ticks_)return {B::no_rule,0,selected.item};
        if(!bare_hand_enabled_)return {B::unverified_context,0,selected.item};
        ticks=mining_ticks_(mining_context_,aim.state);
    }else{
        if(!tool_ticks_)return {B::no_rule,0,selected.item};
        if(!tool_enabled_)return {B::unverified_context,0,selected.item};
        ticks=tool_ticks_(tool_context_,aim.state,selected);
    }
    if(!ticks||ticks>12000)return {B::unknown_timing,0,selected.item};
    return {B::none,ticks,selected.item};
}
bool GameplayControls::close_inventory(Gameplay& g){
    if(g.container_id()>0&&!g.request_close_container())return false;
    inventory_=false;return true;
}
ControlResult GameplayControls::update(Gameplay&g,const WorldQuery&w,double elapsed,const ControlFrame&in){
    ControlResult out{};
    if(g.dead()){
        inventory_=false;mining_={};pending_finish_={};restart_delay_ticks_=0;held_mining_ticks_=0;was_mining_=in.mine_held;blocked_until_release_=in.mine_held;
        was_jump_=in.move.jump;out.dead=true;if(in.respawn_pressed&&!g.request_respawn())out.action_failed=true;
        return out;
    }
    if(!g.ready()){
        reset();return out;
    }
    if(!previously_ready_){previously_ready_=true;blocked_until_release_=in.mine_held;was_jump_=in.move.jump;}
    if(g.container_id()!=shown_container_){
        // The authoritative remote menu can close without this controller's
        // close button (server event, direct request, dimension/session UI).
        // Do not trap movement and held actions behind a stale menu latch.
        if(shown_container_>0&&g.container_id()<=0)inventory_=false;
        shown_container_=g.container_id();container_page_=0;
    }
    if(in.inventory_toggle&&!g.server_directed_pending()&&g.container_id()<=0){
        if(inventory_)inventory_=false;
        else if(g.mount_inventory_available()){
            // Vanilla inventory key while mounted requests the actual mount
            // screen. Never open a guessed local modal or duplicate a pending
            // server request; CB MountScreenOpen establishes layout/readiness.
            if(!g.mount_inventory_pending()&&!g.request_mount_inventory())out.action_failed=true;
        }else inventory_=true;
    }
    if(g.container_id()>0){
        inventory_=true;
        container_page_=std::min(container_page_,inventory_page_count(g)-1);
    }
    if(in.trade_select_pressed&&!g.request_trade_offer(in.trade_offer_index))out.action_failed=true;
    if(in.stonecut_select_pressed&&!g.request_stonecut_option(in.stonecut_option_index))out.action_failed=true;
    if(in.close_pressed){
        if(!close_inventory(g))out.action_failed=true;
    }
    out.inventory=inventory_;
    if(in.flight_toggle_pressed&&!inventory_&&!g.request_flight(!g.movement_tuning().flying))out.action_failed=true;
    if(!inventory_&&in.move.jump&&!was_jump_&&g.can_start_glide()&&!g.request_glide())out.action_failed=true;
    was_jump_=in.move.jump;
    out.ticks=g.update(elapsed,inventory_?Input{}:in.move,w);
    out.aim=g.target(w);
    const bool may_mine=in.mine_held&&!inventory_;
    if(!in.mine_held){blocked_until_release_=false;pending_finish_={};restart_delay_ticks_=0;}
    else if(inventory_){pending_finish_={};blocked_until_release_=true;}
    if(may_mine&&pending_finish_.hit){
        BlockCell current=w.block?w.block(w.context,pending_finish_.block.x,pending_finish_.block.y,pending_finish_.block.z):BlockCell{};
        // Only authoritative changed state can retire an in-flight finish.
        // Unloaded old target is not a successful break; a deliberate change
        // of aim may start a different loaded target after a small delay.
        if((current.loaded&&current.state!=pending_finish_.state)||(out.aim.hit&&!same_block(pending_finish_,out.aim))){
            pending_finish_={};blocked_until_release_=false;restart_delay_ticks_=5;
        }
    }
    if(restart_delay_ticks_)restart_delay_ticks_-=std::min(restart_delay_ticks_,uint32_t(out.ticks));
    ItemStack held{};
    const bool held_known=g.action_hotbar_item(size_t(g.selected_slot()),held);
    const bool changed_tool=mining_.hit&&(g.selected_slot()!=mining_start_slot_||
        (mining_start_item_known_&&held_known&&held.item!=mining_start_item_));
    if(mining_.hit&&(!may_mine||!same_block(mining_,out.aim)||changed_tool)){
        // If authoritative world changed, the prior target is gone; don't send
        // a late cancel against replaced state. For a still-present block, cancel.
        BlockCell current=w.block?w.block(w.context,mining_.block.x,mining_.block.y,mining_.block.z):BlockCell{};
        const bool cancel_failed=current.loaded&&current.state==mining_.state&&!g.dig(EventKind::dig_cancel,mining_);
        if(cancel_failed)out.action_failed=true;
        const bool changed=current.loaded&&current.state!=mining_.state;
        mining_={};held_mining_ticks_=0;
        blocked_until_release_=in.mine_held&&(!may_mine||cancel_failed);
        if(may_mine&&!cancel_failed)restart_delay_ticks_=changed?5:1;
    }
    bool began=false;
    if(may_mine&&!mining_.hit&&!blocked_until_release_&&!restart_delay_ticks_&&!pending_finish_.hit&&out.aim.hit){
        if(g.dig(EventKind::dig_start,out.aim)){
            if(g.creative_mode()){
                // Vanilla creative break is evaluated on START. Wait for the
                // authoritative changed block; never invent a local deletion
                // or send a survival finish/cancel for this instant action.
                pending_finish_=out.aim;blocked_until_release_=true;
            }else {mining_=out.aim;held_mining_ticks_=0;began=true;mining_start_slot_=g.selected_slot();mining_start_item_=held.item;mining_start_item_known_=held_known;}
        }
        else {out.action_failed=true;blocked_until_release_=true;}
    }
    // Expose the exact predicate that permits verified held timing. This
    // remains an observation, not an authorization to begin mining.
    out.mining_timing=inspect_mining(g,mining_.hit?mining_:out.aim);
    const uint32_t required=may_mine&&mining_.hit?out.mining_timing.ticks:0;
    if(!required)held_mining_ticks_=0;
    else if(began||required!=mining_required_||out.mining_timing.item!=mining_item_)held_mining_ticks_=0;
    else held_mining_ticks_=std::min(required,held_mining_ticks_+out.ticks);
    mining_required_=required;mining_item_=out.mining_timing.item;
    if(required)out.mining_progress=double(held_mining_ticks_)/required;
    const bool held_complete=required&&held_mining_ticks_>=required;
    if((in.finish_pressed||held_complete)&&mining_.hit&&same_block(mining_,out.aim)&&may_mine){
        if(g.dig(EventKind::dig_finish,mining_)){pending_finish_=mining_;mining_={};held_mining_ticks_=0;blocked_until_release_=true;}
        else out.action_failed=true;
    }
    if(!inventory_&&in.use_pressed&&out.aim.hit&&!g.use_block(out.aim))out.action_failed=true;
    if(!inventory_&&in.use_item_pressed&&!g.use_item(0,in.server_decides_use))out.action_failed=true;
    if(in.release_item_pressed&&g.item_use_pending()&&!g.release_item())out.action_failed=true;
    if(!inventory_&&in.interact_pressed&&!g.interact_entity(in.attack_entity_id,in.interact_offset,in.interact_secondary))out.action_failed=true;
    if(!inventory_&&in.attack_pressed&&!g.attack_entity(in.attack_entity_id))out.action_failed=true;
    if(!inventory_&&in.punch_pressed&&!g.punch())out.action_failed=true;
    if(!inventory_&&in.drop_pressed&&!g.drop_selected(in.drop_stack))out.action_failed=true;
    if(inventory_&&(in.drag_pressed||in.drag_held||in.drag_released)){
        // Explicit modifier/gesture from caller; no automatic drag on taps.
        if(in.drag_pressed&&!g.begin_drag(in.drag_one))out.action_failed=true;
        if((in.drag_pressed||in.drag_held)&&g.drag_active()){
            int slot=-1;
            if(g.container_id()>=0)slot=menu_hit_slot(g,container_page_,in.touch_x,in.touch_y);
            if(slot>=0){g.add_drag_slot(size_t(slot));if(!g.container_known())out.action_failed=true;}
        }
        if(in.drag_released&&g.drag_active()&&!g.end_drag())out.action_failed=true;
    }else if(in.touch_pressed&&in.touch_x>=0&&in.touch_x<320&&in.touch_y>=0&&in.touch_y<240){
        if(inventory_){
            int mode=in.hotbar_swap_index>=0?2:in.shift_click?1:0;int button=mode==2?in.hotbar_swap_index:mode==1?0:in.secondary_click?1:0;
            const int slot=menu_hit_slot(g,container_page_,in.touch_x,in.touch_y);
            if(g.enchanting_container()&&in.touch_y<28){
                // Explicit touchscreen option 0/1/2. Server checks the offer.
                size_t option=std::min(size_t(2),size_t(in.touch_x)/107);if(!g.request_enchant_option(option))out.action_failed=true;
            }else if(g.merchant_container()&&in.touch_y<28){
                // Explicit touchscreen selector: left/right browse only; center
                // submits current exact server offer. No background trade action.
                if(in.touch_x<80)g.browse_trade(-1);
                else if(in.touch_x>=240)g.browse_trade(1);
                else if(!g.request_trade_offer(g.trade_browse_index()))out.action_failed=true;
            }else if(slot>=0){
                const bool enabled=g.menu_slot_actionable(size_t(slot))||g.server_directed_actionable(slot,button,mode);
                if(enabled&&!g.request_click(slot,button,mode,mode==1||mode==2||(mode==0&&g.server_directed_actionable(slot,button,mode))))out.action_failed=true;
            }else if(g.container_id()>0&&in.touch_y>=184&&in.touch_y<216){
                if(in.touch_x<80&&container_page_>0)--container_page_;
                else if(in.touch_x>=240&&container_page_+1<inventory_page_count(g))++container_page_;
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
