#pragma once
#include "native_module_ui.hpp"
#include <charconv>
#include <limits>
namespace mc {
// This is an independently compiled module's small preference schema, not
// permission to interpret arbitrary Java/TOML/config file contents. Values
// survive per-instance resets, and are validated again by module activation.
enum class NativePreferenceKind:uint8_t {toggle,integer,choice};
struct NativePreferenceChoice {std::string value,label;};
struct NativePreferenceSetting {
    std::string id,label,description,default_value;
    NativePreferenceKind kind=NativePreferenceKind::toggle;
    int32_t minimum=0,maximum=1,step=1;
    std::vector<NativePreferenceChoice> choices;
    bool accepts(std::string_view value)const{
        if(kind==NativePreferenceKind::toggle)return value=="0"||value=="1";
        if(kind==NativePreferenceKind::choice)return std::any_of(choices.begin(),choices.end(),[&](const auto& c){return c.value==value;});
        if(kind!=NativePreferenceKind::integer||value.empty()||value.size()>11||step<=0||minimum>maximum)return false;
        int32_t parsed=0;const auto r=std::from_chars(value.data(),value.data()+value.size(),parsed);
        return r.ec==std::errc{}&&r.ptr==value.data()+value.size()&&std::to_string(parsed)==value&&parsed>=minimum&&parsed<=maximum&&((int64_t(parsed)-minimum)%step)==0;
    }
    bool valid()const{
        if(!native_ui_identifier(id)||label.empty()||label.size()>96||description.size()>256||uint8_t(kind)>uint8_t(NativePreferenceKind::choice)||!accepts(default_value))return false;
        if(kind!=NativePreferenceKind::choice)return choices.empty();
        if(choices.empty()||choices.size()>16)return false;
        for(size_t i=0;i<choices.size();++i){const auto& c=choices[i];if(!native_ui_identifier(c.value)||c.label.empty()||c.label.size()>96)return false;for(size_t j=0;j<i;++j)if(choices[j].value==c.value)return false;}return true;
    }
};
struct NativeModulePreferenceSpec {
    std::string module,label;std::vector<NativePreferenceSetting> settings;
    bool valid()const{if(!native_ui_identifier(module)||label.empty()||label.size()>96||settings.size()>24)return false;
        for(size_t i=0;i<settings.size();++i){if(!settings[i].valid())return false;for(size_t j=0;j<i;++j)if(settings[j].id==settings[i].id)return false;}return true;}
    const NativePreferenceSetting* find(std::string_view id)const{for(const auto& row:settings)if(row.id==id)return &row;return nullptr;}
};
struct NativePreferenceValue {std::string module,setting,value;};
inline bool native_preference_token(std::string_view value){
    if(native_ui_identifier(value))return true;
    if(value.empty()||value.size()>11)return false;
    int32_t number=0;const auto r=std::from_chars(value.data(),value.data()+value.size(),number);
    return r.ec==std::errc{}&&r.ptr==value.data()+value.size()&&std::to_string(number)==value;
}
inline bool valid_native_preferences(const std::vector<NativePreferenceValue>& rows){
    if(rows.size()>64)return false;
    for(size_t i=0;i<rows.size();++i){const auto& row=rows[i];if(!native_ui_identifier(row.module)||!native_ui_identifier(row.setting)||!native_preference_token(row.value))return false;for(size_t j=0;j<i;++j)if(rows[j].module==row.module&&rows[j].setting==row.setting)return false;}return true;
}
inline std::string serialize_native_preferences(const std::vector<NativePreferenceValue>& rows){
    if(!valid_native_preferences(rows))return {};
    std::string out="VLNP1 "+std::to_string(rows.size())+"\n";for(const auto& row:rows)out+=row.module+" "+row.setting+" "+row.value+"\n";return out+"END\n";
}
inline bool parse_native_preferences(std::string_view bytes,std::vector<NativePreferenceValue>& out){
    if(bytes.size()>12544)return false;
    auto line=[&](){auto e=bytes.find('\n');if(e==bytes.npos)return std::string_view{};auto row=bytes.substr(0,e);bytes.remove_prefix(e+1);return row;};
    const auto header=line();if(header.rfind("VLNP1 ",0)!=0)return false;const auto count_text=header.substr(6);unsigned count=0;if(count_text.empty()||count_text.size()>2)return false;
    const auto parsed=std::from_chars(count_text.data(),count_text.data()+count_text.size(),count);if(parsed.ec!=std::errc{}||parsed.ptr!=count_text.data()+count_text.size()||std::to_string(count)!=count_text||count>64)return false;
    std::vector<NativePreferenceValue> next;next.reserve(count);for(unsigned i=0;i<count;++i){const auto row=line();const auto a=row.find(' ');if(a==row.npos)return false;const auto b=row.find(' ',a+1);if(b==row.npos)return false;next.push_back({std::string(row.substr(0,a)),std::string(row.substr(a+1,b-a-1)),std::string(row.substr(b+1))});}
    if(bytes!="END\n"||!valid_native_preferences(next))return false;
    out=std::move(next);return true;
}
inline bool validate_native_preference_changes(const std::vector<NativePreferenceValue>& old,const std::vector<NativePreferenceValue>& next,const std::vector<NativeModulePreferenceSpec>& specs){
    if(!valid_native_preferences(old)||!valid_native_preferences(next)||specs.size()>8)return false;
    for(size_t i=0;i<specs.size();++i){if(!specs[i].valid())return false;for(size_t j=0;j<i;++j)if(specs[j].module==specs[i].module)return false;}
    for(const auto& row:next){
        if(std::any_of(old.begin(),old.end(),[&](const auto& prior){return prior.module==row.module&&prior.setting==row.setting&&prior.value==row.value;}))continue;
        bool accepted=false;for(const auto& spec:specs)if(spec.module==row.module){const auto* setting=spec.find(row.setting);accepted=setting&&setting->accepts(row.value);}
        if(!accepted)return false;
    }return true;
}
// Resolve only the exact current compiled module. An obsolete/invalid saved
// setting for this module must be repaired explicitly, never silently applied.
inline bool resolve_native_preferences(const NativeModulePreferenceSpec& spec,const std::vector<NativePreferenceValue>& saved,std::vector<NativePreferenceValue>& out){
    if(!spec.valid()||!valid_native_preferences(saved))return false;
    std::vector<NativePreferenceValue> next;next.reserve(spec.settings.size());for(const auto& row:spec.settings)next.push_back({spec.module,row.id,row.default_value});
    for(const auto& value:saved)if(value.module==spec.module){const auto* setting=spec.find(value.setting);if(!setting||!setting->accepts(value.value))return false;for(auto& row:next)if(row.setting==value.setting)row.value=value.value;}
    out=std::move(next);return true;
}
struct NativeModulePreferenceEditor {
    std::vector<NativePreferenceValue> draft;
    bool set(const NativeModulePreferenceSpec& spec,std::string_view id,std::string_view value){
        const auto* setting=spec.find(id);if(!spec.valid()||!setting||!setting->accepts(value))return false;
        auto next=draft;for(auto& row:next)if(row.module==spec.module&&row.setting==id){row.value=value;if(!valid_native_preferences(next))return false;draft=std::move(next);return true;}
        next.push_back({spec.module,std::string(id),std::string(value)});if(!valid_native_preferences(next))return false;draft=std::move(next);return true;
    }
    bool reset(std::string_view module,std::string_view id){const auto count=draft.size();draft.erase(std::remove_if(draft.begin(),draft.end(),[&](const auto& row){return row.module==module&&row.setting==id;}),draft.end());return count!=draft.size();}
};
}
