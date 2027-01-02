#pragma once
#include "native_module_ui.hpp"
#include <optional>
namespace mc {
// Values are explicit module-owned observed state, not inferred from user
// presses. A successful dispatch is a request, never proof of a server change.
struct NativeUiObservedAction {
    std::string id,detail;
    bool available=false,known=false,toggled=false;
    size_t selected_choice=0;
};
enum class NativeActionPanelKey {none,up,down,left,right,accept,cancel,press,release};
struct NativeModuleActionPanel {
    std::string module,note;
    NativeUiContext context=NativeUiContext::authenticated_world;
    uint64_t connection=0,world=0;
    size_t selected=0,choice=0;
    bool visible=false,choosing=false,holding=false;
    std::string held_action;
    std::vector<NativeUiObservedAction> observed;
    const NativeUiRegistry::Entry* entry(const NativeUiRegistry& registry)const{
        const auto* e=registry.find(module);return visible&&e&&registry.ready(module,context,connection,world)?e:nullptr;
    }
    bool open(const NativeUiRegistry& registry,std::string id,NativeUiContext mode,uint64_t conn,uint64_t dim,std::vector<NativeUiObservedAction> values){
        close(registry);module=std::move(id);context=mode;connection=conn;world=dim;visible=true;
        if(!entry(registry)||!refresh(registry,std::move(values))){close(registry);return false;}return true;
    }
    bool refresh(const NativeUiRegistry& registry,std::vector<NativeUiObservedAction> values){
        const auto* e=entry(registry);if(!e||values.size()!=e->module.actions.size()||values.size()>24){close(registry);return false;}
        for(size_t i=0;i<values.size();++i){const auto& a=e->module.actions[i];const auto& v=values[i];if(v.id!=a.id||v.detail.size()>256||(a.kind==NativeUiActionKind::choice&&v.known&&v.selected_choice>=a.choices.size())){close(registry);return false;}}
        observed=std::move(values);selected=observed.empty()?0:std::min(selected,observed.size()-1);return true;
    }
    bool allowed(const NativeUiRegistry& registry,size_t row)const{
        const auto* e=entry(registry);return e&&row<observed.size()&&row<e->module.actions.size()&&observed[row].available&&registry.action_ready(module,e->module.actions[row].id,context,connection,world);
    }
    void release(const NativeUiRegistry& registry){if(holding){registry.dispatch({module,held_action,context,connection,world,false},true);holding=false;held_action.clear();}}
    void close(const NativeUiRegistry& registry){release(registry);*this={};}
    bool touch(const NativeUiRegistry& registry,int x,int y,bool edge_down,bool edge_up){
        if(edge_up&&holding)return input(registry,NativeActionPanelKey::release,true);
        if(holding||!edge_down||x<0||x>=320||y<0||y>=240)return false;
        const auto* e=entry(registry);if(!e){close(registry);return false;}
        if(y>=208){if(x<154)return input(registry,NativeActionPanelKey::cancel,true);
            if(choosing)return input(registry,NativeActionPanelKey::accept,true);
            if(!allowed(registry,selected))return false;
            return input(registry,e->module.actions[selected].kind==NativeUiActionKind::hold?NativeActionPanelKey::press:NativeActionPanelKey::accept,true);
        }
        if(y>=184&&y<206){const int delta=x<160?-5:5;
            if(choosing){const auto& action=e->module.actions[selected];choice=size_t(std::clamp(int(choice)+delta,0,int(action.choices.size()-1)));}
            else if(!observed.empty())selected=size_t(std::clamp(int(selected)+delta,0,int(observed.size()-1)));
            return true;
        }
        if(y>=34&&y<184){const size_t row=size_t((y-34)/30);
            if(choosing){const auto& action=e->module.actions[selected];const size_t target=choice/5*5+row;if(target<action.choices.size()){choice=target;return true;}}
            else{const size_t target=selected/5*5+row;if(target<observed.size()){selected=target;return true;}}
        }
        return false;
    }
    bool input(const NativeUiRegistry& registry,NativeActionPanelKey key,bool explicit_edge){
        if(!explicit_edge)return false;
        const auto* e=entry(registry);if(!e){close(registry);return false;}
        if(key==NativeActionPanelKey::release){if(!holding)return false;release(registry);return true;}
        if(key==NativeActionPanelKey::cancel){if(choosing){choosing=false;return true;}close(registry);return true;}
        if(holding)return false;
        if(observed.empty())return false;
        if(!choosing&&(key==NativeActionPanelKey::up||key==NativeActionPanelKey::down)){selected=size_t(std::clamp(int(selected)+(key==NativeActionPanelKey::up?-1:1),0,int(observed.size()-1)));return true;}
        if(!allowed(registry,selected))return false;
        const auto& action=e->module.actions[selected];
        if(choosing){
            if(action.kind!=NativeUiActionKind::choice||action.choices.empty()){choosing=false;return false;}
            if(key==NativeActionPanelKey::left||key==NativeActionPanelKey::right||key==NativeActionPanelKey::up||key==NativeActionPanelKey::down){int delta=(key==NativeActionPanelKey::left||key==NativeActionPanelKey::up)?-1:1;choice=size_t(std::clamp(int(choice)+delta,0,int(action.choices.size()-1)));return true;}
            if(key==NativeActionPanelKey::accept){const bool sent=registry.dispatch({module,action.id,context,connection,world,true,choice},true);choosing=false;note=sent?"Native action requested":"Action unavailable";return sent;}
            return false;
        }
        if(key!=NativeActionPanelKey::accept&&key!=NativeActionPanelKey::press)return false;
        if(action.kind==NativeUiActionKind::choice){choosing=true;choice=observed[selected].known?observed[selected].selected_choice:0;return true;}
        if(action.kind==NativeUiActionKind::hold&&key!=NativeActionPanelKey::press)return false; // explicit down then release only.
        const bool sent=registry.dispatch({module,action.id,context,connection,world,true},true);
        if(sent&&action.kind==NativeUiActionKind::hold){holding=true;held_action=action.id;}
        note=sent?"Native action requested":"Action unavailable";return sent;
    }
};
}
