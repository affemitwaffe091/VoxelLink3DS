#pragma once
#include "gameplay.hpp"
namespace mc {
// Caller owns buttons and modes; caller supplies only explicit human input.
// No unsolicited movement, mining completion, or combat actions.
struct ControlFrame {
    Input move{};
    bool mine_held=false, use_pressed=false, finish_pressed=false;
    bool inventory_toggle=false, close_pressed=false;
    bool touch_pressed=false;
    int touch_x=0,touch_y=0;
};
struct ControlResult {
    unsigned ticks=0;
    bool mining=false, inventory=false, action_failed=false;
    BlockHit aim{};
};
class GameplayControls {
public:
    void reset(){*this=GameplayControls{};}
    ControlResult update(Gameplay&,const WorldQuery&,double,const ControlFrame&);
    bool inventory()const{return inventory_;}
    // Explicit keyboard submit, no invented signed chat.
    bool submit_chat(Gameplay&g,const std::string&s){return g.send_chat(s);}
    // Grid hit test: 9 columns, 4 rows; actual player slots 9..44.
    static int inventory_slot(int x,int y);
private:
    bool inventory_=false, was_mining_=false, blocked_until_release_=false, previously_ready_=false;
    BlockHit mining_{};
};
}
