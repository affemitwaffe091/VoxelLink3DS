#pragma once
#include "native_menu_ui.hpp"
#include "gameplay.hpp"
#include <limits>
namespace mc {
// Actual domain snapshots retain full-width stable internal item IDs and
// authoritative component values. No integer narrowing or inferred Java item
// behavior. Heap-backed bound; generic UI only consumes observed values.
struct NativeMenuPresentation {
    NativeMenuObservedState state;
    std::vector<ItemStack> items;
    std::vector<std::string> status_lines;
    bool pending=false,timed_out=false,close_requested=false;
    bool valid()const{
        if(items.size()!=state.slot_count||items.size()>NativeMenuSchema::slot_cap||status_lines.size()>6)return false;
        for(const auto& line:status_lines)if(line.size()>256)return false;
        for(size_t i=0;i<items.size();++i)if(state.known[i]&&(items[i].count<0||items[i].count>99999))return false;
        return true;
    }
};
enum class NativeMenuFocusKind : uint8_t {slot,button};
struct NativeMenuFocus {
    NativeMenuFocusKind kind=NativeMenuFocusKind::slot;size_t index=0,status_index=0;
    const NativeMenuRect* rect(const NativeMenuSchema& schema)const{
        if(kind==NativeMenuFocusKind::slot)return index<schema.slots.size()?&schema.slots[index].rect:nullptr;
        return index<schema.buttons.size()?&schema.buttons[index].rect:nullptr;
    }
    void reset(const NativeMenuSchema& schema){kind=schema.slots.empty()?NativeMenuFocusKind::button:NativeMenuFocusKind::slot;index=status_index=0;}
    void move_status(size_t count,int delta){if(!count)status_index=0;else status_index=size_t(std::clamp(int(status_index)+delta,0,int(count)-1));}
    bool move(const NativeMenuSchema& schema,int dx,int dy){
        if((!dx&&!dy)||dx<-1||dx>1||dy<-1||dy>1)return false;
        const auto* old=rect(schema);if(!old){reset(schema);return rect(schema)!=nullptr;}
        const int ox=int(old->x)*2+old->w,oy=int(old->y)*2+old->h;
        int best=std::numeric_limits<int>::max();NativeMenuFocus candidate=*this;
        auto consider=[&](NativeMenuFocusKind k,size_t i,const NativeMenuRect& r){const int x=int(r.x)*2+r.w-ox,y=int(r.y)*2+r.h-oy;
            const int forward=x*dx+y*dy;if(forward<=0)return;const int perpendicular=std::abs(x*dy-y*dx);
            const int score=forward*forward+4*perpendicular*perpendicular;if(score<best){best=score;candidate={k,i,status_index};}};
        for(size_t i=0;i<schema.slots.size();++i)consider(NativeMenuFocusKind::slot,i,schema.slots[i].rect);
        for(size_t i=0;i<schema.buttons.size();++i)consider(NativeMenuFocusKind::button,i,schema.buttons[i].rect);
        if(best==std::numeric_limits<int>::max())return false;
        *this=candidate;return true;
    }
    std::optional<NativeMenuIntent> activate(const NativeMenuUi& ui,const NativeMenuObservedState& state,uint8_t action,bool explicit_edge)const{
        const auto* r=rect(ui.schema);if(!r)return {};
        return kind==NativeMenuFocusKind::slot?ui.slot_action(state,r->x+r->w/2,r->y+r->h/2,action,explicit_edge):ui.button_action(state,r->x+r->w/2,r->y+r->h/2,explicit_edge);
    }
};
}
