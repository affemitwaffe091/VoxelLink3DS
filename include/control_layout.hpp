#pragma once
#include <array>
#include <algorithm>
#include <cstdint>
namespace mc {
// Native HID button positions only. START remains a fixed emergency exit;
// analog digital aliases and touchscreen are never translated.
inline constexpr std::array<uint32_t,13> play_buttons={
  1u<<0,1u<<1,1u<<2,1u<<4,1u<<5,1u<<6,1u<<7,
  1u<<8,1u<<9,1u<<10,1u<<11,1u<<14,1u<<15
};
inline constexpr std::array<const char*,13> button_names={
  "A","B","SELECT","Right","Left","Up","Down","R","L","X","Y","ZL","ZR"
};
inline constexpr std::array<const char*,13> action_names={
  "Sneak","Jump","Pause","Chat","Sprint","View","Drop",
  "Next slot","Previous slot","Inventory","Crafting","Use","Attack"
};
inline constexpr std::array<const char*,13> action_names_de={
  "Ducken","Springen","Pause","Chat","Sprint","Ansicht","Fallenlassen",
  "Nächster Platz","Vorheriger Platz","Inventar","Herstellen","Nutzen","Angreifen"
};
struct HudRect {
    int x,y,w,h;
    constexpr bool contains(int px,int py)const{
        return px>=x&&px<x+w&&py>=y&&py<y+h;
    }
};
constexpr bool overlap(HudRect a,HudRect b){
    return a.x<b.x+b.w&&b.x<a.x+a.w&&a.y<b.y+b.h&&b.y<a.y+a.h;
}
inline constexpr std::array<HudRect,7> default_touch_layout{{
    {8,8,148,54},{164,8,148,54},{164,66,46,25},{214,66,46,25},
    {264,66,48,25},{164,96,46,23},{214,96,46,23}
}};
inline constexpr std::array<uint16_t,8> default_extension_shortcuts{{66,67,68,69,20,8,21,23}};
inline constexpr std::array<const char*,7> touch_names={"Move","Look","Jump","Use","Attack","Run","Sneak"};
inline constexpr std::array<const char*,7> touch_names_de={"Laufen","Kamera","Sprung","Nutzen","Angriff","Sprint","Ducken"};
struct ControlLayout {
    // Assignment maps a canonical action to the physical key. Swapping
    // preserves access to every action and never creates two simultaneous actions.
    std::array<uint8_t,13> bindings{{0,1,2,3,4,5,6,7,8,9,10,11,12}};
    std::array<HudRect,7> touch=default_touch_layout;
    std::array<uint16_t,8> extension_shortcuts=default_extension_shortcuts;
    bool sprint_toggle=false,sneak_toggle=false;
    bool german=false;
    bool valid()const{
        uint32_t seen=0;
        for(auto usage:extension_shortcuts)if(usage<4||usage>231)return false;
        for(auto b:bindings){if(b>=bindings.size()||(seen&(1u<<b)))return false;seen|=1u<<b;}
        constexpr HudRect reserved[]={{0,64,160,56},{264,96,48,23}};
        for(size_t i=0;i<touch.size();++i){
            auto r=touch[i];
            const int minw=i<2?48:30,minh=i<2?30:18;
            if(r.x<0||r.y<0||r.w<minw||r.h<minh||r.x>320-r.w||r.y>120-r.h)return false;
            for(auto fixed:reserved)if(overlap(r,fixed))return false;
            for(size_t j=0;j<i;++j)if(overlap(r,touch[j]))return false;
        }
        return true;
    }
    bool assign(unsigned action,unsigned physical){
        if(!valid()||action>=bindings.size()||physical>=bindings.size())return false;
        auto found=std::find(bindings.begin(),bindings.end(),physical);
        std::swap(*found,bindings[action]);return true;
    }
    uint32_t remap(uint32_t raw)const{
        if(!valid())return raw;
        uint32_t mask=0;for(auto b:play_buttons)mask|=b;
        uint32_t result=raw&~mask;
        for(size_t i=0;i<play_buttons.size();++i)
            if(raw&play_buttons[bindings[i]])result|=play_buttons[i];
        return result;
    }
    bool edit(unsigned index,HudRect r){
        if(index>=touch.size())return false;
        auto old=touch[index];touch[index]=r;
        if(!valid()){touch[index]=old;return false;}
        return true;
    }
    const char* tr(const char* en,const char* de)const{return german?de:en;}
};
struct ActionToggle {
    bool sprint=false,sneak=false;
    void reset(){sprint=sneak=false;}
    // Edge-triggered toggles coexist with ordinary analog sprint gestures.
    void update(bool sprint_down,bool sprint_held,bool sneak_down,bool sneak_held,const ControlLayout& layout){
        if(layout.sprint_toggle){if(sprint_down)sprint=!sprint;}else sprint=sprint_held;
        if(layout.sneak_toggle){if(sneak_down)sneak=!sneak;}else sneak=sneak_held;
    }
};
}
