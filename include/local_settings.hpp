#pragma once
#include "gameplay_ui.hpp"
#include "native_mods.hpp"
#include "native_fabric_profile.hpp"
#include "native_ui_bindings.hpp"
#include <istream>
namespace mc {
inline bool valid_resource_selection(const std::string& s){
    if(s.empty())return true;
    if(s.size()>120||s.size()<5||s.front()=='.'||s.compare(s.size()-4,4,".zip")!=0)return false;
    for(unsigned char c:s)if(c<32||c>126||c=='/'||c=='\\'||c==':'||c=='"'||c=='<'||c=='>'||c=='|'||c=='?'||c=='*')return false;
    return true;
}
inline constexpr size_t resource_pack_stack_cap=4;
inline bool same_pack_name(std::string_view a,std::string_view b){
    if(a.size()!=b.size())return false;
    auto fold=[](unsigned char c){return c>='A'&&c<='Z'?c+32:c;};
    for(size_t i=0;i<a.size();++i)if(fold(a[i])!=fold(b[i]))return false;
    return true;
}
inline bool valid_resource_stack(const std::vector<std::string>& names){
    if(names.size()>resource_pack_stack_cap)return false;
    for(size_t i=0;i<names.size();++i){
        if(names[i].empty()||!valid_resource_selection(names[i]))return false;
        for(size_t j=0;j<i;++j)if(same_pack_name(names[i],names[j]))return false;
    }
    return true;
}
// Per-instance requests sent through the actual Java client-information
// packet. Server view distance and client render distance are independent.
struct OnlinePreferences {
    uint8_t server_distance=8,chat_visibility=0,skin_parts=0x7f,main_hand=1,particles=2;
    bool chat_colors=true,text_filtering=true,allows_listing=false;
    bool defaults()const{return server_distance==8&&chat_visibility==0&&skin_parts==0x7f&&main_hand==1&&particles==2&&chat_colors&&text_filtering&&!allows_listing;}
    bool valid()const{return server_distance>=2&&server_distance<=12&&chat_visibility<=2&&skin_parts<=0x7f&&main_hand<=1&&particles<=2;}
};
struct LocalSettings {
    InputProfile input{};unsigned volume=40;NativeMods mods{};
    // Legacy highest-priority pack for old callers. New callers must use
    // set_resource_packs so the ordered vector and compatibility field agree.
    std::string resource_pack;
    std::vector<std::string> resource_packs{};
    OnlinePreferences online{};
    NativeFabricProfile fabric{};
    std::vector<NativeUiBinding> native_ui_bindings{};
};
inline std::vector<std::string> effective_resource_packs(const LocalSettings& s){
    if(!s.resource_packs.empty())return s.resource_packs;
    return s.resource_pack.empty()?std::vector<std::string>{}:std::vector<std::string>{s.resource_pack};
}
inline bool set_resource_packs(LocalSettings& s,std::vector<std::string> names){
    if(!valid_resource_stack(names))return false;
    s.resource_pack=names.empty()?std::string{}:names.back();s.resource_packs=std::move(names);return true;
}
inline bool valid_resource_settings(const LocalSettings& s){
    return valid_resource_selection(s.resource_pack)&&valid_resource_stack(effective_resource_packs(s))&&
        (s.resource_packs.empty()||s.resource_pack==s.resource_packs.back());
}
bool read_local_settings(std::istream&,LocalSettings&);
std::string serialize_local_settings(const LocalSettings&);
// Read the newest valid journal slot, or the pre-existing VLS1 settings file.
// Absent/corrupt settings never overwrite a user file. No account data.
bool load_local_settings(const std::string& path,LocalSettings&);
// FAT-compatible two-slot journal; old active and legacy files remain intact.
// Only a previously validated inactive slot may be rewritten.
bool save_local_settings(const std::string& path,const LocalSettings&);
}
