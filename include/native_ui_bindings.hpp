#pragma once
#include "native_module_ui.hpp"
#include <array>
#include <limits>
namespace mc {
// No credentials or commands. Stable module/action IDs preserve optional
// custom extension bindings when a profile's module is not installed yet.
inline std::string serialize_native_ui_bindings(const std::vector<NativeUiBinding>& bindings){
    if(!valid_native_ui_bindings(bindings))return {};
    std::string out="VLNUI1 "+std::to_string(bindings.size())+"\n";
    for(const auto& b:bindings)out+=b.module+" "+b.action+" "+std::to_string(b.hid_usage)+"\n";
    return out+"END\n";
}
inline bool parse_native_ui_bindings(std::string_view bytes,std::vector<NativeUiBinding>& out){
    if(bytes.size()>6144)return false;
    auto line=[&](){auto e=bytes.find('\n');if(e==bytes.npos)return std::string_view{};auto row=bytes.substr(0,e);bytes.remove_prefix(e+1);return row;};
    auto number=[](std::string_view token,unsigned maximum,unsigned& value){if(token.empty()||token.size()>3)return false;value=0;for(char c:token){if(c<'0'||c>'9')return false;value=value*10+unsigned(c-'0');if(value>maximum)return false;}return true;};
    const auto header=line();if(header.rfind("VLNUI1 ",0)!=0)return false;unsigned count=0;if(!number(header.substr(7),32,count))return false;
    std::vector<NativeUiBinding> next;next.reserve(count);
    for(unsigned i=0;i<count;++i){const auto row=line();auto a=row.find(' ');if(a==row.npos)return false;auto b=row.find(' ',a+1);if(b==row.npos)return false;
        unsigned usage=0;if(!number(row.substr(b+1),231,usage))return false;
        next.push_back({std::string(row.substr(0,a)),std::string(row.substr(a+1,b-a-1)),uint16_t(usage)});
    }
    if(bytes!="END\n"||!valid_native_ui_bindings(next))return false;
    out=std::move(next);return true;
}
// Exact previously saved absent bindings may be retained or removed. New or
// modified rows require an actual compiled descriptor/action supplied by the
// current launcher, never an arbitrary archive or raw command.
inline bool validate_native_ui_binding_changes(const std::vector<NativeUiBinding>& prior,const std::vector<NativeUiBinding>& next,const std::vector<NativeUiModule>& modules){
    if(!valid_native_ui_bindings(prior)||!valid_native_ui_bindings(next)||modules.size()>64)return false;
    for(size_t i=0;i<modules.size();++i){if(!modules[i].valid())return false;for(size_t j=0;j<i;++j)if(modules[i].id==modules[j].id)return false;}
    for(const auto& row:next){
        bool retained=false;for(const auto& old:prior)if(old.module==row.module&&old.action==row.action&&old.hid_usage==row.hid_usage){retained=true;break;}
        if(retained)continue;
        bool supported=false;
        for(const auto& module:modules)if(module.id==row.module&&(module.support==NativeUiSupport::native_ready||module.support==NativeUiSupport::partial))
            for(const auto& action:module.actions)if(action.id==row.action&&action.supported&&action.kind!=NativeUiActionKind::choice)supported=true;
        if(!supported)return false;
    }
    return true;
}
struct NativeUiBindingEditor {
    std::vector<NativeUiBinding> draft;
    bool assign(const NativeUiModule& module,std::string_view action,uint16_t usage){
        // Launcher receives actual compiled descriptors from the owner, not
        // active executable callbacks. A saved binding grants no runtime rights.
        if(!module.valid()||usage<4||usage>231)return false;
        const auto option=std::find_if(module.actions.begin(),module.actions.end(),[&](const auto& descriptor){return descriptor.id==action&&descriptor.supported&&descriptor.kind!=NativeUiActionKind::choice;});
        if(option==module.actions.end()||(module.support!=NativeUiSupport::native_ready&&module.support!=NativeUiSupport::partial))return false;
        auto next=draft;for(auto& b:next){if(b.module==module.id&&b.action==action){b.hid_usage=usage;if(!valid_native_ui_bindings(next))return false;draft=std::move(next);return true;}if(b.hid_usage==usage)return false;}
        next.push_back({module.id,std::string(action),usage});if(!valid_native_ui_bindings(next))return false;draft=std::move(next);return true;
    }
    bool assign(const NativeUiRegistry& registry,std::string_view module,std::string_view action,uint16_t usage){const auto* entry=registry.find(module);return entry&&assign(entry->module,action,usage);}
    bool remove(std::string_view module,std::string_view action){const auto before=draft.size();draft.erase(std::remove_if(draft.begin(),draft.end(),[&](const auto& b){return b.module==module&&b.action==action;}),draft.end());return before!=draft.size();}
};
// Optional custom keyboard only, never account/chat/server address inputs.
// A down edge is accepted once. Release remains bound to the exact original
// module/action/connection/world even if the user's draft bindings change.
class NativeUiKeyRouter {
    struct Held {std::string module,action;NativeUiContext context=NativeUiContext::local_only;uint64_t connection=0,world=0;bool captured=false,hold=false;};
    std::array<Held,232> held_{};
public:
    bool edge(const NativeUiRegistry& registry,const std::vector<NativeUiBinding>& bindings,uint16_t usage,bool down,bool explicit_keyboard,NativeUiContext context,uint64_t conn,uint64_t world){
        if(usage<4||usage>=held_.size()||!explicit_keyboard)return false;
        auto& current=held_[usage];
        if(!down){if(!current.captured)return false;const auto capture=std::move(current);current={};if(!capture.hold)return true;return registry.dispatch({capture.module,capture.action,capture.context,capture.connection,capture.world,false},true);}
        if(current.captured)return false;
        const auto binding=std::find_if(bindings.begin(),bindings.end(),[&](const auto& b){return b.hid_usage==usage;});if(binding==bindings.end())return false;
        const auto* entry=registry.find(binding->module);if(!entry)return false;
        const auto action=std::find_if(entry->module.actions.begin(),entry->module.actions.end(),[&](const auto& a){return a.id==binding->action;});
        if(action==entry->module.actions.end()||action->kind==NativeUiActionKind::choice||action->context!=context)return false;
        if(!registry.dispatch({binding->module,binding->action,context,conn,world,true},true))return false;
        current={binding->module,binding->action,context,conn,world,true,action->kind==NativeUiActionKind::hold};return true;
    }
    void focus_lost(const NativeUiRegistry& registry){for(uint16_t i=4;i<held_.size();++i)if(held_[i].captured)edge(registry,{},i,false,true,NativeUiContext::local_only,0,0);}
    void disconnected(){for(auto& key:held_)key={};} // registry owner already ran local module reset; no wire releases.
};
}
