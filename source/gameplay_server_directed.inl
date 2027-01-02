#include "gameplay.hpp"
namespace mc {
// Actual Vanilla handles a validated ordinary click, then reconciles the
// client's optional changed-slot predictions. Send none for this explicitly
// selected operation; an actually observed empty cursor is represented exactly.
// Restricted ordinary pickup/deposit with an observed unhashable stack uses an
// explicitly incomplete prior-carried hint, never a fabricated post-click stack.
// This is not permission to bypass server slot/recipe restrictions, nor a
// successful local transaction. Wait for actual changed slots/cursor/snapshot.
bool Gameplay::server_directed_result_status(int32_t slot,bool& known)const{
    known=false;
    if((container_id_==0||table_container())&&slot==0){known=craft_result_known_;return true;}
    if(furnace_container()&&slot==2){known=true;return true;}
    if(stonecutter_container()&&slot==1){known=stonecut_result_known_;return true;}
    if(merchant_container()&&slot==2){known=merchant_result_known_;return true;}
    if(anvil_container()&&slot==2){known=anvil_result_known_;int32_t cost=0;if(!creative_mode()&&experience_known_&&menu_property(0,cost)&&(cost>39||cost>int32_t(experience_level_)))known=false;return true;}
    if(grindstone_container()&&slot==2){known=grindstone_result_known_;return true;}
    if(cartography_container()&&slot==2){known=cartography_result_known_;return true;}
    if(smithing_container()&&slot==3){known=smith_result_known_;return true;}
    if(loom_container()&&slot==3){known=loom_result_known_;return true;}
    return false;
}
bool Gameplay::server_directed_result_source(int32_t slot)const{bool known=false;return server_directed_result_status(slot,known);}
void Gameplay::server_directed_result_inputs(int32_t slot,unsigned& begin,unsigned& end)const{
    begin=end=0;
    if(slot==0&&(container_id_==0||table_container())){begin=1;end=table_container()?10:5;}
    else if((slot==2&&(anvil_container()||merchant_container()||grindstone_container()||cartography_container()))||(slot==3&&(smithing_container()||loom_container()))||(slot==1&&stonecutter_container()))end=unsigned(slot);
}
bool Gameplay::server_directed_actionable(int32_t slot,int32_t button,int32_t mode)const{
    if(!ready_||confirm_pending_||dead()||drag_active_||recipe_place_pending_||server_directed_pending_||book_edit_pending_||!container_known_||cursor_prediction_||slot<0||size_t(slot)>=slot_count_||slot_predictions_[size_t(slot)]||(!mapped_menu()&&(container_id_!=0||slot_count_!=46)))return false;
    if(mount_container()&&slot<2)return false; // actual special equipment slots remain read-only pending exact eligibility
    bool result_known=false;
    if(server_directed_result_status(slot,result_known)){
        if(!result_known||!slots_[slot].count||cursor_.count||!cursor_.hashable()||button||!(mode==0||mode==1))return false;
        unsigned begin=0,end=0;server_directed_result_inputs(slot,begin,end);
        for(unsigned i=begin;i<end;++i)if(slot_predictions_[i])return false;
        // Exact observed nonempty output and empty cursor; an ordinary left
        // click is legitimate even when its recipe/components are unknown.
        // Never fabricate consumed ingredients or output/cursor hash.
        return true;
    }
    if(mode==0){
        if(button!=0&&button!=1)return false;
        const bool player_area=container_id_==0?slot>=9&&slot<=45:mapped_menu()&&size_t(slot)>=menu_player_base();
        if(!player_area&&!ordinary_container()&&!mount_container())return false;
        // Never swap or merge two stacks here. Only take an observed unknown
        // patch into an actually empty cursor, or put such a cursor into an
        // actually empty ordinary slot. Vanilla remains sole authority.
        if(cursor_.count){
            if(cursor_.hashable()||slots_[slot].count)return false;
            if(shulker_container()&&size_t(slot)<generic_chest_slots_)return false;
        }else if(!cursor_.hashable()||!slots_[slot].count||slots_[slot].hashable())return false;
        return true;
    }
    if(cursor_.count||!cursor_.hashable())return false;
    if(mode==1){if(button||!slots_[slot].count)return false;}
    else if(mode==2){if(button<0||(button>8&&!(container_id_==0&&button==40)))return false;}
    else if(mode==4){if((button!=0&&button!=1)||!slots_[slot].count)return false;}
    else return false;
    if(beacon_container()&&slot==0&&beacon_pending_)return false;
    if(enchanting_container()&&slot<2&&enchant_pending_)return false;
    const bool player=container_id_==0;
    const bool ordinary=ordinary_container()||mount_container();
    const bool player_area=player?slot>=9&&slot<=45:mapped_menu()&&size_t(slot)>=menu_player_base();
    // No direct known-forbidden armor removal or special slot throwing/swap.
    if(player&&slot>=5&&slot<=8){
        if(mode==2){const size_t dest=button==40?45:36+size_t(button);if(slot_predictions_[dest]||!equipment_click_allowed(size_t(slot),slots_[dest]))return false;}
        else if(!equipment_click_allowed(size_t(slot),{}))return false;
    }
    if(mode==4)return (player_area||ordinary||(player&&slot>=5&&slot<=8));
    if(mode==2){
        if(!player_area&&!ordinary&&!(player&&slot>=5&&slot<=8))return false;
        const size_t dest=button==40?45:(player?36:slot_count_-9)+size_t(button);
        if(dest>=slot_count_||dest==size_t(slot)||slot_predictions_[dest]||(!slots_[slot].count&&!slots_[dest].count))return false;
        if(shulker_container()&&size_t(slot)<generic_chest_slots_&&slots_[dest].count&&!storage_fit(slots_[dest]))return false;
    }
    if(mode==1&&shulker_container()&&size_t(slot)>=generic_chest_slots_&&!storage_fit(slots_[slot]))return false;
    return true;
}
bool Gameplay::request_server_directed_click(int32_t slot,int32_t button,int32_t mode){
    if(!server_directed_actionable(slot,button,mode))return false;
    GameplayEvent e{};e.kind=EventKind::click_slot;e.container=container_id_;e.state=container_state_;e.slot=slot;e.button=button;e.mode=mode;e.slot_item=slots_[slot];e.carried=cursor_;e.server_directed_click=true;e.server_directed_cursor_hint=mode==0;e.server_directed_result_take=mode==0&&server_directed_result_source(slot);fill_drag_layout(e);
    if(!send(e))return false;
    server_directed_pending_=true;server_directed_seen_=server_directed_timed_out_=false;server_directed_ticks_=server_directed_quiet_=0;
    server_directed_source_=slot;server_directed_destination_=-1;server_directed_source_seen_=server_directed_destination_seen_=false;server_directed_cursor_required_=mode==0;server_directed_cursor_seen_=false;
    server_directed_input_begin_=server_directed_input_end_=0;
    if(mode==2)server_directed_destination_=button==40?45:int32_t(container_id_==0?36:slot_count_-9)+button;
    if((mode==1||e.server_directed_result_take)&&server_directed_result_source(slot)){
        // Result may remain visually identical after a server consumes inputs.
        // A cursor pickup requires actual cursor plus source/input observation.
        server_directed_result_inputs(slot,server_directed_input_begin_,server_directed_input_end_);
    }
    ghost_recipe_known_=false;return true;
}
void Gameplay::clear_server_directed(){server_directed_pending_=server_directed_seen_=server_directed_timed_out_=false;server_directed_ticks_=server_directed_quiet_=0;server_directed_source_=server_directed_destination_=-1;server_directed_input_begin_=server_directed_input_end_=0;server_directed_source_seen_=server_directed_destination_seen_=server_directed_cursor_required_=server_directed_cursor_seen_=false;}
void Gameplay::server_directed_observed(int32_t slot,bool complete){
    if(!server_directed_pending_)return;
    if(complete){clear_server_directed();return;}
    if(slot>=0){
        if(slot==server_directed_source_||(unsigned(slot)>=server_directed_input_begin_&&unsigned(slot)<server_directed_input_end_))server_directed_source_seen_=true;
        if(slot==server_directed_destination_)server_directed_destination_seen_=true;
    }else if(server_directed_cursor_required_)server_directed_cursor_seen_=true;
    // Unrelated inventory updates (e.g. pickup, equipment changes) must never
    // settle this operation. Swap requires both exact affected slots.
    server_directed_seen_=server_directed_source_seen_&&(server_directed_destination_<0||server_directed_destination_seen_)&&(!server_directed_cursor_required_||server_directed_cursor_seen_);
    if(server_directed_seen_)server_directed_quiet_=0;
}
void Gameplay::server_directed_tick(){
    if(!server_directed_pending_)return;
    // Incremental responses may span multiple network frames. Settle only
    // after actual observations and two quiet game ticks.
    if(server_directed_seen_&&++server_directed_quiet_>=2){clear_server_directed();return;}
    if(++server_directed_ticks_>=100){
        // No response is not a successful no-op. Stop accepting clicks on
        // this window until an actual snapshot/reopen confirms its contents.
        clear_server_directed();server_directed_timed_out_=true;container_known_=false;clear_predictions();invalidate_player_inventory();
    }
}
}
