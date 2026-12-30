#pragma once
#include "gameplay.hpp"
namespace mc {
// Caller owns buttons and modes; caller supplies only explicit human input.
// No unsolicited movement, mining completion, or combat actions.
struct ControlFrame {
    Input move{};
    bool mine_held=false, use_pressed=false, finish_pressed=false;
    bool use_item_pressed=false,release_item_pressed=false,interact_pressed=false;
    Vec3 interact_offset{};bool interact_secondary=false;
    bool inventory_toggle=false, close_pressed=false,respawn_pressed=false;
    // Explicit user-selected entity ID; never auto-select a nearby entity.
    bool attack_pressed=false, punch_pressed=false, drop_pressed=false, drop_stack=false;
    int32_t attack_entity_id=-1;
    bool touch_pressed=false,secondary_click=false; // explicit modifier + touch
    int touch_x=0,touch_y=0;
};
using BareHandMiningTicks=uint32_t (*)(void*,uint32_t state); // 0 unknown/unsupported
struct ControlResult {
    unsigned ticks=0;
    bool mining=false, inventory=false, action_failed=false,dead=false;
    double mining_progress=0; // verified held bare-hand progress only, never a world mutation
    BlockHit aim{};
};
class GameplayControls {
public:
    void reset(){*this=GameplayControls{};}
    ControlResult update(Gameplay&,const WorldQuery&,double,const ControlFrame&);
    bool inventory()const{return inventory_;}
    // Caller establishes actual survival mode and no active mining modifiers.
    // Default disabled. Still requires known empty selected stack and ordinary
    // dry grounded movement; no autonomous mining without held user input.
    void set_bare_hand_mining(BareHandMiningTicks query,void* context,bool survival,bool modifiers_known_clear){mining_ticks_=query;mining_context_=context;bare_hand_enabled_=survival&&modifiers_known_clear;}
    size_t container_page()const{return container_page_;}
    // Explicit keyboard submit, no invented signed chat.
    bool submit_chat(Gameplay&g,const std::string&s){return g.send_chat(s);}
    // Grid hit test: 9 columns, 4 rows; actual player slots 9..44.
    static int inventory_slot(int x,int y);
    static int crafting_input_slot(int x,int y);
private:
    bool inventory_=false, was_mining_=false, blocked_until_release_=false, previously_ready_=false;
    BlockHit mining_{};
    BareHandMiningTicks mining_ticks_=nullptr;void* mining_context_=nullptr;bool bare_hand_enabled_=false;
    uint32_t held_mining_ticks_=0;
    int32_t shown_container_=-1;
    size_t container_page_=0;
};
}
