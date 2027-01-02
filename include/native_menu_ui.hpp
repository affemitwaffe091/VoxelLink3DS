#pragma once
#include "native_module_ui.hpp"
#include <array>
#include <optional>
namespace mc {
// Compiled module declares the layout independently of the server's numerical
// registry. It becomes usable only when the actual module/session resolves the
// exact menu type, slot count and state. No layout is executable code.
struct NativeMenuRect {
    uint16_t x=0,y=0,w=0,h=0;
    bool valid()const{return w>=20&&h>=20&&x<320&&y>=24&&y<198&&uint32_t(x)+w<=320&&uint32_t(y)+h<=198;}
    bool hit(int px,int py)const{return px>=x&&py>=y&&px<int(x)+w&&py<int(y)+h;}
    bool overlaps(const NativeMenuRect& b)const{return x<uint32_t(b.x)+b.w&&b.x<uint32_t(x)+w&&y<uint32_t(b.y)+b.h&&b.y<uint32_t(y)+h;}
};
enum NativeMenuAction : uint8_t { native_menu_pickup=1u,native_menu_quick=2u,native_menu_swap=4u,native_menu_drop=8u };
inline constexpr uint8_t native_menu_actions=15;
enum class NativeMenuSlotKind : uint8_t {inventory,output,equipment,read_only};
struct NativeMenuSlot {
    uint8_t wire_slot=0;
    NativeMenuRect rect;
    NativeMenuSlotKind kind=NativeMenuSlotKind::read_only;
    uint8_t allowed=0;
};
struct NativeMenuButton {std::string action,label;NativeMenuRect rect;};
struct NativeMenuSchema {
    static constexpr size_t slot_cap=90,button_cap=16;
    std::string module,menu_type,title;
    uint8_t slot_count=0;
    std::vector<NativeMenuSlot> slots;
    std::vector<NativeMenuButton> buttons;
    bool valid()const{
        if(!native_ui_identifier(module)||!native_ui_identifier(menu_type)||title.size()>96||slot_count>slot_cap||slots.size()>slot_count||buttons.size()>button_cap)return false;
        for(size_t i=0;i<slots.size();++i){const auto& cell=slots[i];if(cell.wire_slot>=slot_count||!cell.rect.valid()||uint8_t(cell.kind)>uint8_t(NativeMenuSlotKind::read_only)||(cell.allowed&~native_menu_actions)||(cell.kind==NativeMenuSlotKind::read_only&&cell.allowed))return false;
            for(size_t j=0;j<i;++j)if(cell.wire_slot==slots[j].wire_slot||cell.rect.overlaps(slots[j].rect))return false;
        }
        for(size_t i=0;i<buttons.size();++i){const auto& button=buttons[i];if(!native_ui_identifier(button.action)||button.label.empty()||button.label.size()>96||!button.rect.valid())return false;
            for(const auto& cell:slots)if(button.rect.overlaps(cell.rect))return false;
            for(size_t j=0;j<i;++j)if(button.action==buttons[j].action||button.rect.overlaps(buttons[j].rect))return false;
        }
        return !slots.empty()||!buttons.empty();
    }
};
struct NativeMenuObservedState {
    uint64_t connection=0,world=0,revision=0;
    int32_t window=-1,state=-1;
    uint8_t slot_count=0;
    std::array<uint8_t,NativeMenuSchema::slot_cap> action_policy{};
    std::array<bool,NativeMenuSchema::slot_cap> known{};
    std::array<bool,NativeMenuSchema::button_cap> button_allowed{};
    bool joined=false,ready=false;
};
struct NativeMenuIntent {
    uint64_t connection=0,world=0,revision=0;
    int32_t window=-1,state=-1;
    uint8_t slot=0,action=0;std::string module,menu_type,button;
};
struct NativeMenuUi {
    NativeMenuSchema schema;
    NativeMenuObservedState captured{};
    bool visible=false;
    void close(){*this={};}
    bool open(const NativeMenuSchema& definition,const NativeMenuObservedState& observed,std::string_view resolved_type,bool module_ready){
        if(!module_ready||!observed.joined||!observed.ready||!observed.connection||!observed.revision||observed.window<=0||observed.state<0||resolved_type!=definition.menu_type||!definition.valid()||observed.slot_count!=definition.slot_count){close();return false;}
        close();schema=definition;captured=observed;visible=true;return true;
    }
    bool valid(const NativeMenuObservedState& state)const{
        return visible&&state.joined&&state.ready&&state.connection==captured.connection&&state.world==captured.world&&state.revision==captured.revision&&state.window==captured.window&&state.state==captured.state&&state.slot_count==captured.slot_count;
    }
    std::optional<NativeMenuIntent> slot_action(const NativeMenuObservedState& actual,int x,int y,uint8_t action,bool explicit_edge)const{
        if(!explicit_edge||!valid(actual)||!action||(action&(action-1))||(action&~native_menu_actions))return {};
        for(const auto& cell:schema.slots)if(cell.rect.hit(x,y)){
            if(!actual.known[cell.wire_slot]||!(actual.action_policy[cell.wire_slot]&action)||!(cell.allowed&action))return {};
            return NativeMenuIntent{actual.connection,actual.world,actual.revision,actual.window,actual.state,cell.wire_slot,action,schema.module,schema.menu_type,{}};
        }return {};
    }
    std::optional<NativeMenuIntent> button_action(const NativeMenuObservedState& actual,int x,int y,bool explicit_edge)const{
        if(!explicit_edge||!valid(actual))return {};
        for(size_t i=0;i<schema.buttons.size();++i)if(schema.buttons[i].rect.hit(x,y)){if(!actual.button_allowed[i])return {};return NativeMenuIntent{actual.connection,actual.world,actual.revision,actual.window,actual.state,0,0,schema.module,schema.menu_type,schema.buttons[i].action};}
        return {};
    }
};
}
