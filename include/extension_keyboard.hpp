#pragma once
#include "control_layout.hpp"
#include <array>
namespace mc {
// HID usage IDs, independent of Qt or Nintendo digital aliases. Events carry
// only user-pressed virtual keys, never text passwords/account data or packets.
struct ExtensionKey { HudRect rect{};uint16_t usage=0;const char* label=""; };
inline constexpr std::array<ExtensionKey,55> extension_keys{{
    // Function row
    {{0,34,26,25},58,"F1"},{{26,34,27,25},59,"F2"},{{53,34,27,25},60,"F3"},{{80,34,27,25},61,"F4"},
    {{107,34,26,25},62,"F5"},{{133,34,27,25},63,"F6"},{{160,34,27,25},64,"F7"},{{187,34,26,25},65,"F8"},
    {{213,34,27,25},66,"F9"},{{240,34,27,25},67,"F10"},{{267,34,26,25},68,"F11"},{{293,34,27,25},69,"F12"},
    // Digit row, QWERTY rows and common control keys.
    {{0,60,32,28},30,"1"},{{32,60,32,28},31,"2"},{{64,60,32,28},32,"3"},{{96,60,32,28},33,"4"},
    {{128,60,32,28},34,"5"},{{160,60,32,28},35,"6"},{{192,60,32,28},36,"7"},{{224,60,32,28},37,"8"},
    {{256,60,32,28},38,"9"},{{288,60,32,28},39,"0"},
    {{0,89,32,28},20,"Q"},{{32,89,32,28},26,"W"},{{64,89,32,28},8,"E"},{{96,89,32,28},21,"R"},
    {{128,89,32,28},23,"T"},{{160,89,32,28},28,"Y"},{{192,89,32,28},24,"U"},{{224,89,32,28},12,"I"},
    {{256,89,32,28},18,"O"},{{288,89,32,28},19,"P"},
    {{0,118,32,28},4,"A"},{{32,118,32,28},22,"S"},{{64,118,32,28},7,"D"},{{96,118,32,28},9,"F"},
    {{128,118,32,28},10,"G"},{{160,118,32,28},11,"H"},{{192,118,32,28},13,"J"},{{224,118,32,28},14,"K"},
    {{256,118,32,28},15,"L"},{{288,118,32,28},40,"Enter"},
    {{0,147,32,28},29,"Z"},{{32,147,32,28},27,"X"},{{64,147,32,28},6,"C"},{{96,147,32,28},25,"V"},
    {{128,147,32,28},5,"B"},{{160,147,32,28},17,"N"},{{192,147,32,28},16,"M"},{{224,147,48,28},43,"Tab"},
    {{272,147,48,28},41,"Esc"},{{0,176,48,29},42,"Back"},{{48,176,176,29},44,"Space"},
    {{224,176,48,29},80,"Left"},{{272,176,48,29},79,"Right"}
}};
// Secondary PC keyboard page: navigation, punctuation and keypad, real HID usages.
inline constexpr std::array<ExtensionKey,42> extension_extra_keys{{
    {{0,34,53,23},45,"-"},{{53,34,53,23},46,"="},{{106,34,54,23},47,"["},{{160,34,53,23},48,"]"},{{213,34,53,23},49,"Backslash"},{{266,34,54,23},51,";"},
    {{0,58,53,23},52,"'"},{{53,58,53,23},53,"Grave"},{{106,58,54,23},54,","},{{160,58,53,23},55,"."},{{213,58,53,23},56,"/"},{{266,58,54,23},57,"Caps"},
    {{0,82,53,23},70,"PrtSc"},{{53,82,53,23},71,"Scroll"},{{106,82,54,23},72,"Pause"},{{160,82,53,23},73,"Insert"},{{213,82,53,23},74,"Home"},{{266,82,54,23},75,"PgUp"},
    {{0,106,53,23},76,"Delete"},{{53,106,53,23},77,"End"},{{106,106,54,23},78,"PgDn"},{{160,106,53,23},81,"Down"},{{213,106,53,23},82,"Up"},{{266,106,54,23},101,"Menu"},
    {{0,130,53,23},83,"Num"},{{53,130,53,23},84,"KP /"},{{106,130,54,23},85,"KP *"},{{160,130,53,23},86,"KP -"},{{213,130,53,23},87,"KP +"},{{266,130,54,23},88,"KP Enter"},
    {{0,154,53,23},89,"KP 1"},{{53,154,53,23},90,"KP 2"},{{106,154,54,23},91,"KP 3"},{{160,154,53,23},92,"KP 4"},{{213,154,53,23},93,"KP 5"},{{266,154,54,23},94,"KP 6"},
    {{0,178,53,23},95,"KP 7"},{{53,178,53,23},96,"KP 8"},{{106,178,54,23},97,"KP 9"},{{160,178,53,23},98,"KP 0"},{{213,178,53,23},99,"KP ."},{{266,178,54,23},100,"ISO"}
}};
inline const char* extension_key_label(uint16_t usage){for(auto key:extension_keys)if(key.usage==usage)return key.label;for(auto key:extension_extra_keys)if(key.usage==usage)return key.label;return "HID";}
inline uint16_t cycle_extension_usage(uint16_t usage,int delta){
    const size_t total=extension_keys.size()+extension_extra_keys.size();size_t pos=0;
    for(size_t i=0;i<extension_keys.size();++i)if(extension_keys[i].usage==usage)pos=i;
    for(size_t i=0;i<extension_extra_keys.size();++i)if(extension_extra_keys[i].usage==usage)pos=extension_keys.size()+i;
    pos=(pos+(delta<0?total-1:1))%total;
    return pos<extension_keys.size()?extension_keys[pos].usage:extension_extra_keys[pos-extension_keys.size()].usage;
}
inline constexpr HudRect shortcut_rect(unsigned i){return {4+160*int(i%2),34+43*int(i/2),152,40};}
struct ExtensionKeyboardEvent {uint16_t usage=0;bool down=false;uint8_t modifiers=0;bool valid()const{return usage!=0;}};
struct ExtensionKeyboard {
    static constexpr HudRect back{244,0,76,30},extra_page{166,0,74,30},shift{0,207,80,30},ctrl{80,207,80,30},alt{160,207,80,30},mode{240,207,80,30};
    bool visible=false,quick=false,extra=false;
    uint8_t modifiers=0,captured_mods=0;
    uint16_t captured=0;
    ExtensionKeyboardEvent release(){ExtensionKeyboardEvent e{captured,false,captured_mods};captured=0;captured_mods=0;return e;}
    ExtensionKeyboardEvent touch(bool held,bool pressed,int x,int y,const ControlLayout& layout={}){
        if(!visible||!held)return release();
        if(!pressed)return {};
        if(back.contains(x,y)){visible=false;modifiers=0;return release();}
        if(extra_page.contains(x,y)&&!quick){extra=!extra;return release();}
        if(shift.contains(x,y)){modifiers^=2;return {};}
        if(ctrl.contains(x,y)){modifiers^=1;return {};}
        if(alt.contains(x,y)){modifiers^=4;return {};}
        if(mode.contains(x,y)){quick=!quick;return release();}
        if(quick){
            for(unsigned i=0;i<layout.extension_shortcuts.size();++i)if(shortcut_rect(i).contains(x,y)){
                const auto usage=layout.extension_shortcuts[i];
                if(usage<4||usage>231)return {};
                captured=usage;captured_mods=modifiers;modifiers=0;return {captured,true,captured_mods};
            }
            return {};
        }
        auto select=[&](const auto& keys)->ExtensionKeyboardEvent{for(auto key:keys)if(key.rect.contains(x,y)){
            captured=key.usage;captured_mods=modifiers;modifiers=0;return {captured,true,captured_mods};
        }return {};};
        return extra?select(extension_extra_keys):select(extension_keys);
    }
    ExtensionKeyboardEvent close(){visible=false;modifiers=0;return release();}
};
}
