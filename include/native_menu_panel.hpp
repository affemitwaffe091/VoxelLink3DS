#pragma once
#include "native_menu_gameplay.hpp"
#include "native_menu_presentation.hpp"
namespace mc {
// Actual compiled module owner supplies item components and status text for the
// exact independently observed window. UI rechecks the domain afterwards; no
// optimistic stack count, progression or button state is generated locally.
struct NativeMenuPresentationSource {
    void* context=nullptr;
    bool(*snapshot)(void*,const NativeMenuObservedState&,std::vector<ItemStack>&,std::vector<std::string>&)=nullptr;
};
inline bool same_native_menu_state(const NativeMenuObservedState& a,const NativeMenuObservedState& b){
    return a.connection==b.connection&&a.world==b.world&&a.revision==b.revision&&a.window==b.window&&a.state==b.state&&a.slot_count==b.slot_count&&a.joined==b.joined&&a.ready==b.ready&&a.known==b.known&&a.action_policy==b.action_policy&&a.button_allowed==b.button_allowed;
}
struct NativeMenuPanel {
    NativeMenuUi ui;
    NativeMenuPresentation presentation;
    NativeMenuFocus focus;
    NativeMenuPresentationSource source;
    bool open(const NativeMenuSchema& schema,NativeMenuGameplay& gameplay,NativeMenuPresentationSource owner){
        close_local();NativeMenuObservedState actual;
        if(!owner.snapshot||!gameplay.observe(actual)||!ui.open(schema,actual,schema.menu_type,true))return false;
        source=owner;focus.reset(schema);return refresh(gameplay);
    }
    void close_local(){ui.close();presentation={};focus={};source={};}
    bool refresh(NativeMenuGameplay& gameplay){
        if(!ui.visible||!source.snapshot)return false;
        NativeMenuObservedState before,after;
        if(!gameplay.observe(before)||before.revision<ui.captured.revision||before.connection!=ui.captured.connection||before.world!=ui.captured.world||before.window!=ui.captured.window||before.slot_count!=ui.schema.slot_count){close_local();return false;}
        NativeMenuPresentation next;next.state=before;
        if(!source.snapshot(source.context,before,next.items,next.status_lines)||!next.valid()||!gameplay.observe(after)||!same_native_menu_state(before,after)){close_local();return false;}
        next.pending=gameplay.pending();next.timed_out=gameplay.timed_out();next.close_requested=presentation.close_requested;
        if(!ui.valid(before)){const auto schema=ui.schema;if(!ui.open(schema,before,schema.menu_type,true)){close_local();return false;}}
        presentation=std::move(next);return true;
    }
    bool submit(NativeMenuGameplay& gameplay,const std::optional<NativeMenuIntent>& intent,bool explicit_edge){
        if(!explicit_edge||!intent||!ui.visible||presentation.pending||presentation.timed_out||presentation.close_requested||!ui.valid(presentation.state))return false;
        if(!gameplay.dispatch(*intent,true))return false;
        presentation.pending=gameplay.pending();presentation.timed_out=gameplay.timed_out();return true;
    }
    bool touch(NativeMenuGameplay& gameplay,int x,int y,uint8_t action,bool explicit_edge){
        if(!explicit_edge||!ui.visible)return false;
        if(y>=208&&y<240){if(x<120){presentation.close_requested=true;return true;}if(x<222)focus.move_status(presentation.status_lines.size(),-1);else focus.move_status(presentation.status_lines.size(),1);return true;}
        for(size_t i=0;i<ui.schema.slots.size();++i)if(ui.schema.slots[i].rect.hit(x,y)){focus.kind=NativeMenuFocusKind::slot;focus.index=i;return submit(gameplay,ui.slot_action(presentation.state,x,y,action,true),true);}
        for(size_t i=0;i<ui.schema.buttons.size();++i)if(ui.schema.buttons[i].rect.hit(x,y)){focus.kind=NativeMenuFocusKind::button;focus.index=i;return submit(gameplay,ui.button_action(presentation.state,x,y,true),true);}
        return false;
    }
    bool activate(NativeMenuGameplay& gameplay,uint8_t action,bool explicit_edge){return submit(gameplay,focus.activate(ui,presentation.state,action,explicit_edge),explicit_edge);}
};
}
