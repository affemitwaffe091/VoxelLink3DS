#pragma once
#include "gameplay.hpp"

namespace mc {
// Inputs are press edges, never the state of a held shoulder.
constexpr int cycle_slot(int current,bool previous,bool next){
    return (current+9+int(next)-int(previous))%9;
}

struct ForwardSprint {
    uint64_t first=0;
    bool armed=false,forward=false,running=false;
    void apply(Input& input,uint64_t now){
        if(input.sneak||input.forward<-.25f){*this={};return;}
        if(armed&&(now<first||now-first>300))armed=false;
        if(input.forward<=.25f)forward=running=false;
        else if(!forward&&input.forward>=.7f){
            forward=true;
            running=armed;
            armed=!running;
            first=now;
        }
        input.sprint|=running;
    }
};

// Indices follow inventory_view order. 36..39 are the 2x2 inputs, 40 the result.
struct InventoryFocus {
    int index=0;
    void open(bool crafting,int selected){index=crafting?36:27+selected;}
    void move(int dx,int dy,int count){
        if(count<=0){index=0;return;}
        if(index>=count)index=count-1;
        if(index>=36){
            if(index==40){if(dx<0)index=37;else if(dy>0)index=3;}
            else if(dy>0)index=index>=38?index-38:index+2;
            else if(dy<0&&index>=38)index-=2;
            else if(dx>0)index=index%2?40:index+1;
            else if(dx<0&&index%2)--index;
        }else if(dy<0&&index<9&&count==41)index=index<2?38+index:40;
        else if(dy&&index+9*dy>=0&&index+9*dy<36&&index+9*dy<count)index+=9*dy;
        else if(dx&&index%9+dx>=0&&index%9+dx<9&&index+dx<count)index+=dx;
    }
};
}
