#pragma once
#include <array>
#include <string>
#include <string_view>
#include <vector>
#include <utility>
namespace mc {
// This is an instance compatibility preference, never a JVM loader or
// authorization to join a client-required Fabric server. A disabled profile
// may retain its draft selections without changing ordinary Vanilla play.
inline constexpr size_t native_fabric_module_cap=8;
inline bool native_fabric_version_token(std::string_view value,size_t cap=80){
    if(value.empty()||value.size()>cap)return false;
    auto alpha=[](char c){return(c>='a'&&c<='z')||(c>='A'&&c<='Z');};
    auto digit=[](char c){return c>='0'&&c<='9';};
    if(!alpha(value.front())&&!digit(value.front()))return false;
    for(char c:value)if(!alpha(c)&&!digit(c)&&c!='.'&&c!='+'&&c!='-'&&c!='_')return false;
    return value.find("..")==value.npos;
}
inline bool native_fabric_module_id(std::string_view value){
    if(value.size()<2||value.size()>64||value.front()<'a'||value.front()>'z')return false;
    for(char c:value)if((c<'a'||c>'z')&&(c<'0'||c>'9')&&c!='_'&&c!='-')return false;
    return true;
}
struct NativeFabricProfile {
    bool enabled=false;
    std::string target_game,loader_version,api_version;
    std::vector<std::string> modules;
    bool defaults()const{return !enabled&&target_game.empty()&&loader_version.empty()&&api_version.empty()&&modules.empty();}
    bool valid()const{
        if(defaults())return true;
        if(!native_fabric_version_token(target_game,64)||(!loader_version.empty()&&!native_fabric_version_token(loader_version))||
           (!api_version.empty()&&!native_fabric_version_token(api_version))||modules.size()>native_fabric_module_cap)return false;
        for(size_t i=0;i<modules.size();++i){if(!native_fabric_module_id(modules[i]))return false;for(size_t j=0;j<i;++j)if(modules[i]==modules[j])return false;}
        return true;
    }
    bool complete_selection()const{return enabled&&valid()&&!loader_version.empty()&&!api_version.empty();}
    bool operator==(const NativeFabricProfile& v)const{return enabled==v.enabled&&target_game==v.target_game&&loader_version==v.loader_version&&api_version==v.api_version&&modules==v.modules;}
};
inline std::string serialize_native_fabric_profile(const NativeFabricProfile& p){
    if(!p.valid())return {};
    auto token=[](const std::string& value){return value.empty()?std::string("-"):value;};
    std::string out=std::string("fabric ")+(p.enabled?"1":"0")+" "+token(p.target_game)+" "+token(p.loader_version)+" "+token(p.api_version)+" "+std::to_string(p.modules.size())+"\n";
    for(const auto& id:p.modules)out+="module "+id+"\n";
    return out;
}
// Caller supplies the exact final record body, including END. No extra tokens,
// duplicate IDs, unsafe paths, unknown schema or partially parsed output.
inline bool parse_native_fabric_profile(std::string_view bytes,NativeFabricProfile& out){
    if(bytes.size()>1024)return false;
    auto line_end=bytes.find('\n');if(line_end==bytes.npos)return false;
    auto line=bytes.substr(0,line_end);bytes.remove_prefix(line_end+1);
    std::array<std::string_view,6> fields{};size_t pos=0;
    for(size_t i=0;i<fields.size();++i){auto e=line.find(' ',pos);if(e==line.npos)e=line.size();if(e==pos||(i+1<fields.size()?e==line.size():e!=line.size()))return false;fields[i]=line.substr(pos,e-pos);pos=e+1;}
    if(fields[0]!="fabric"||(fields[1]!="0"&&fields[1]!="1")||fields[5].size()!=1||fields[5][0]<'0'||fields[5][0]>'8')return false;
    NativeFabricProfile next;next.enabled=fields[1]=="1";
    auto token=[](std::string_view value){return value=="-"?std::string{}:std::string(value);};
    next.target_game=token(fields[2]);next.loader_version=token(fields[3]);next.api_version=token(fields[4]);
    const unsigned count=unsigned(fields[5][0]-'0');
    for(unsigned n=0;n<count;++n){line_end=bytes.find('\n');if(line_end==bytes.npos)return false;line=bytes.substr(0,line_end);bytes.remove_prefix(line_end+1);if(line.rfind("module ",0)!=0)return false;next.modules.emplace_back(line.substr(7));}
    if(bytes!="END\n"||!next.valid())return false;
    out=std::move(next);return true;
}
}
