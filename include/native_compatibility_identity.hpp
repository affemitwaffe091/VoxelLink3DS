#pragma once
#include "native_fabric_profile.hpp"
#include <cstdint>
namespace mc {
// Exact installed artifact set, not a server numerical registry or executable
// module. Generated facts must separately bind their report and payload hashes.
inline constexpr size_t native_artifact_cap=64;
inline bool native_digest(std::string_view s,size_t n){
    if(s.size()!=n)return false;
    for(char c:s)if((c<'0'||c>'9')&&(c<'a'||c>'f'))return false;
    return true;
}
struct NativeArtifactIdentity {
    std::string mod_id,version;
    uint32_t size=0;
    std::string sha1,sha512;
    bool valid()const{return native_fabric_module_id(mod_id)&&native_fabric_version_token(version,128)&&size>0&&size<=192u*1024u*1024u&&native_digest(sha1,40)&&native_digest(sha512,128);}
    bool operator==(const NativeArtifactIdentity& v)const{return mod_id==v.mod_id&&version==v.version&&size==v.size&&sha1==v.sha1&&sha512==v.sha512;}
};
struct NativeCompatibilityIdentity {
    std::string game_version,fabric_loader,fabric_api;
    uint32_t protocol=0;
    std::vector<NativeArtifactIdentity> artifacts;
    bool valid()const{
        if(!native_fabric_version_token(game_version,64)||!native_fabric_version_token(fabric_loader)||!native_fabric_version_token(fabric_api)||!protocol||artifacts.empty()||artifacts.size()>native_artifact_cap)return false;
        uint64_t bytes=0;
        for(size_t i=0;i<artifacts.size();++i){
            const auto& a=artifacts[i];if(!a.valid()||(i&&artifacts[i-1].mod_id>=a.mod_id))return false;
            bytes+=a.size;if(bytes>512u*1024u*1024u)return false;
        }
        return true;
    }
    bool matches_profile(const NativeFabricProfile& p)const{return valid()&&p.complete_selection()&&game_version==p.target_game&&fabric_loader==p.loader_version&&fabric_api==p.api_version;}
    bool operator==(const NativeCompatibilityIdentity& v)const{return game_version==v.game_version&&fabric_loader==v.fabric_loader&&fabric_api==v.fabric_api&&protocol==v.protocol&&artifacts==v.artifacts;}
};
}
