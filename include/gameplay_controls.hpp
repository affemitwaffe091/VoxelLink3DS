#pragma once
#include "gameplay.hpp"
namespace mc {
// Caller owns buttons and modes; caller supplies only explicit human input.
// No unsolicited movement, mining completion, or combat actions.
struct ControlFrame {
    Input move{};
    bool mine_held=false, use_pressed=false, finish_pressed=false;
    bool server_decides_use=false;
    bool use_item_pressed=false,release_item_pressed=false,interact_pressed=false;
    Vec3 interact_offset{};bool interact_secondary=false;
    bool inventory_toggle=false, close_pressed=false,respawn_pressed=false,flight_toggle_pressed=false;
    bool stonecut_select_pressed=false;size_t stonecut_option_index=0;
    bool trade_select_pressed=false;size_t trade_offer_index=0;
    // Explicit user-selected entity ID; never auto-select a nearby entity.
    bool attack_pressed=false, punch_pressed=false, drop_pressed=false, drop_stack=false;
    int32_t attack_entity_id=-1;
    bool touch_pressed=false,secondary_click=false;
    bool drag_pressed=false,drag_held=false,drag_released=false,drag_one=false;
    bool shift_click=false;int32_t hotbar_swap_index=-1; // explicit modifier + touch
    int touch_x=0,touch_y=0;
};
using BareHandMiningTicks=uint32_t (*)(void*,uint32_t state); // 0 unknown/unsupported
using ToolMiningTicks=uint32_t (*)(void*,uint32_t state,const ItemStack&);
using DynamicMiningTicks=uint32_t (*)(void*,uint32_t,const ItemStack&,bool,const MovementTuning&,bool,bool);
enum class MiningTimingBlocker : uint8_t { none,not_ready,inventory_open,no_target,not_grounded,in_water,climbing,unknown_slot,projected_slot,unsupported_stack,no_rule,unverified_context,unknown_timing };
struct MiningTiming {MiningTimingBlocker blocker=MiningTimingBlocker::no_target;uint32_t ticks=0;uint32_t item=0;};
enum class UseRoute : uint8_t { item,block,entity };
struct UseResult {UseRoute route=UseRoute::item;bool accepted=false;};
// One explicit user right-click, independent of GPU/render frame.
UseResult use_selected(Gameplay&,const WorldQuery&,bool sneak,bool server_decides,int32_t hand=0);
struct ControlResult {
    unsigned ticks=0;
    bool mining=false, inventory=false, action_failed=false,dead=false;
    double mining_progress=0; // verified held progress only, never a world mutation
    MiningTiming mining_timing{};
    BlockHit aim{};
};
class GameplayControls {
public:
    void reset(){*this=GameplayControls{};}
    ControlResult update(Gameplay&,const WorldQuery&,double,const ControlFrame&);
    bool inventory()const{return inventory_;}
    bool close_inventory(Gameplay&);
    MiningTiming inspect_mining(const Gameplay&,const BlockHit&)const;
    // Caller establishes actual survival mode and no active mining modifiers.
    // Default disabled. Still requires known empty selected stack and ordinary
    // dry grounded movement; no autonomous mining without held user input.
    void set_bare_hand_mining(BareHandMiningTicks query,void* context,bool survival,bool modifiers_known_clear){mining_ticks_=query;mining_context_=context;bare_hand_enabled_=survival&&modifiers_known_clear;}
    void set_tool_mining(ToolMiningTicks query,void* context,bool survival,bool modifiers_known_clear){tool_ticks_=query;tool_context_=context;tool_enabled_=survival&&modifiers_known_clear;if(!query)set_dynamic_mining(nullptr,nullptr,false);}
    void set_dynamic_mining(DynamicMiningTicks query,void* context,bool permitted){dynamic_ticks_=query;dynamic_context_=context;dynamic_enabled_=permitted;}
    size_t container_page()const{return container_page_;}
    // Explicit keyboard submit, no invented signed chat.
    bool submit_chat(Gameplay&g,const std::string&s){return g.send_chat(s);}
    bool submit_anvil_rename(Gameplay&g,const std::string&s){return g.request_anvil_rename(s);}
    // Grid hit test: 9 columns, 4 rows; actual player slots 9..44.
    static int inventory_slot(int x,int y);
    static int crafting_input_slot(int x,int y);
private:
    bool inventory_=false, was_mining_=false, blocked_until_release_=false, previously_ready_=false,was_jump_=false;
    BlockHit mining_{},pending_finish_{};
    uint32_t restart_delay_ticks_=0;
    BareHandMiningTicks mining_ticks_=nullptr;void* mining_context_=nullptr;bool bare_hand_enabled_=false;
    DynamicMiningTicks dynamic_ticks_=nullptr;void* dynamic_context_=nullptr;bool dynamic_enabled_=false;
    ToolMiningTicks tool_ticks_=nullptr;void* tool_context_=nullptr;bool tool_enabled_=false;
    uint32_t held_mining_ticks_=0,mining_required_=0,mining_item_=0;
    int32_t mining_start_slot_=-1;uint32_t mining_start_item_=0;bool mining_start_item_known_=false;
    int32_t shown_container_=-1;
    size_t container_page_=0;
};
}
