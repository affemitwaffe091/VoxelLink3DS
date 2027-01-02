#pragma once
#include "ui_text.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
namespace mc {
// Descriptors are registered by compiled native modules, never by executable
// code or raw callbacks read from a downloaded archive/ZIP. A descriptor alone
// is not evidence that a module, version, packet channel or feature is usable.
enum class NativeUiSupport : uint8_t {archive_only,server_side,resource_only,partial,native_ready,unsupported};
enum class NativeUiActionKind : uint8_t {press,hold,toggle,choice};
enum class NativeUiContext : uint8_t {local_only,authenticated_world};
inline bool native_ui_identifier(std::string_view s){
    if(s.empty()||s.size()>64||s.front()<'a'||s.front()>'z')return false;
    for(char c:s)if((c<'a'||c>'z')&&(c<'0'||c>'9')&&c!='_'&&c!='-'&&c!='.'&&c!=':')return false;
    return s.find("..")!=s.npos?false:true;
}
struct NativeUiAction {
    std::string id,label,description;
    NativeUiActionKind kind=NativeUiActionKind::press;
    NativeUiContext context=NativeUiContext::authenticated_world;
    std::vector<std::string> choices;
    bool supported=true; // actual compiled action; partial module may omit others.
    bool requires_network=false; // compiled capability, never supplied by a downloaded menu.
    bool valid()const{
        if(!native_ui_identifier(id)||label.empty()||label.size()>96||description.size()>256||choices.size()>16)return false;
        if(kind==NativeUiActionKind::choice&&choices.empty())return false;
        if(kind!=NativeUiActionKind::choice&&!choices.empty())return false;
        for(const auto& choice:choices)if(choice.empty()||choice.size()>96)return false;
        return true;
    }
};
struct NativeUiModule {
    std::string id,label,detail;
    NativeUiSupport support=NativeUiSupport::unsupported;
    std::vector<NativeUiAction> actions;
    bool valid()const{
        if(!native_ui_identifier(id)||label.empty()||label.size()>96||detail.size()>256||actions.size()>24)return false;
        for(size_t i=0;i<actions.size();++i){if(!actions[i].valid())return false;for(size_t j=0;j<i;++j)if(actions[i].id==actions[j].id)return false;}
        return true;
    }
};
struct NativeUiEvent {
    std::string_view module,action;
    NativeUiContext context=NativeUiContext::authenticated_world;
    uint64_t connection=0,world=0;
    bool pressed=false;
    size_t choice=0;
};
using NativeUiDispatch=bool(*)(void*,const NativeUiEvent&);
using NativeUiReset=void(*)(void*); // local release/cache cleanup only; no fabricated wire packet.
using NativeUiAuthority=bool(*)(void*,const NativeUiEvent&,bool requires_network);
// Module owner supplies actual callback and activation state (compiled code,
// per-instance selection, exact negotiation, no generic network construction).
class NativeUiRegistry {
public:
    static constexpr size_t module_cap=8;
    struct Entry {NativeUiModule module;NativeUiDispatch dispatch=nullptr;NativeUiReset reset=nullptr;void* context=nullptr;NativeUiAuthority authority=nullptr;void* authority_context=nullptr;bool active=false;uint64_t connection=0,world=0;};
    bool register_module(NativeUiModule module,NativeUiDispatch dispatch=nullptr,void* context=nullptr,NativeUiReset reset=nullptr,NativeUiAuthority authority=nullptr,void* authority_context=nullptr){
        if(entries_.size()>=module_cap||!module.valid()||find(module.id)||(!module.actions.empty()&&!dispatch))return false;
        entries_.push_back({std::move(module),dispatch,reset,context,authority,authority_context,false,0,0});return true;
    }
    const Entry* find(std::string_view id)const{for(const auto& e:entries_)if(e.module.id==id)return &e;return nullptr;}
    const std::vector<Entry>& entries()const{return entries_;}
    bool activate(std::string_view module,uint64_t conn,uint64_t world,bool actual_ready){
        for(auto& e:entries_)if(e.module.id==module){
            const bool authority_ready=conn?e.authority&&e.authority(e.authority_context,{module,{},NativeUiContext::authenticated_world,conn,world,true},false):world==0;
            const bool available=actual_ready&&authority_ready&&e.dispatch&&(e.module.support==NativeUiSupport::native_ready||e.module.support==NativeUiSupport::partial)&&
                std::any_of(e.module.actions.begin(),e.module.actions.end(),[](const auto& action){return action.supported;});
            if(e.active&&(!available||e.connection!=conn||e.world!=world)&&e.reset)e.reset(e.context);
            e.active=available;e.connection=e.active?conn:0;e.world=e.active?world:0;return e.active;
        }return false;
    }
    bool ready(std::string_view module,NativeUiContext mode,uint64_t conn,uint64_t world)const{
        const auto* e=find(module);if(!e||!e->active||!e->dispatch)return false;
        if(mode==NativeUiContext::local_only)return !conn&&!world&&!e->connection&&!e->world;
        return conn&&conn==e->connection&&world==e->world&&e->authority&&e->authority(e->authority_context,{module,{},mode,conn,world,true},false);
    }
    bool action_ready(std::string_view module,std::string_view action,NativeUiContext mode,uint64_t conn,uint64_t world)const{
        const auto* e=find(module);if(!e||!ready(module,mode,conn,world))return false;
        for(const auto& a:e->module.actions)if(a.id==action){
            if(!a.supported||a.context!=mode)return false;
            if(mode==NativeUiContext::local_only)return !a.requires_network;
            return e->authority&&e->authority(e->authority_context,{module,action,mode,conn,world,true},a.requires_network);
        }return false;
    }
    void disconnect(){for(auto& e:entries_)if(e.connection||e.world){if(e.active&&e.reset)e.reset(e.context);e.active=false;e.connection=e.world=0;}}
    void deactivate_all(){for(auto& e:entries_){if(e.active&&e.reset)e.reset(e.context);e.active=false;e.connection=e.world=0;}}
    bool dispatch(const NativeUiEvent& event,bool explicit_user_input)const{
        if(!explicit_user_input)return false;
        const auto* entry=find(event.module);if(!entry||!ready(event.module,event.context,event.connection,event.world))return false;
        for(const auto& action:entry->module.actions)if(action.id==event.action){
            if(!action.supported||action.context!=event.context)return false;
        // Initial admitted world generation is 0; connection is the validity sentinel.
            if(action.context==NativeUiContext::authenticated_world){if(!entry->authority||!entry->authority(entry->authority_context,event,action.requires_network))return false;}
            else if(action.requires_network)return false;
            if(action.kind==NativeUiActionKind::choice){if(!event.pressed||event.choice>=action.choices.size())return false;}
            else if(event.choice)return false;
            if(action.kind!=NativeUiActionKind::hold&&!event.pressed)return false;
            return entry->dispatch(entry->context,event);
        }return false;
    }
private:std::vector<Entry> entries_;
};
// Optional per-instance native key bindings use stable module/action IDs.
// Keys are retained even if a module is currently absent; they dispatch only
// through the registry above. Fixed physical gameplay controls are reserved.
struct NativeUiBinding {
    std::string module,action;uint16_t hid_usage=0;
    bool valid()const{return native_ui_identifier(module)&&native_ui_identifier(action)&&hid_usage>=4&&hid_usage<=231;}
};
inline bool valid_native_ui_bindings(const std::vector<NativeUiBinding>& bindings){
    if(bindings.size()>32)return false;
    for(size_t i=0;i<bindings.size();++i){if(!bindings[i].valid())return false;for(size_t j=0;j<i;++j)if(bindings[i].hid_usage==bindings[j].hid_usage||(bindings[i].module==bindings[j].module&&bindings[i].action==bindings[j].action))return false;}
    return true;
}
}
