#pragma once
#include "app_endpoint.hpp"
#include <istream>
#include <ostream>
#include <vector>
namespace mc {
enum class ServerEdition:uint8_t { java,bedrock };
enum class ServerPurpose:uint8_t { fixture,normal };
struct ServerProfile {
    std::string id;
    ServerEdition edition=ServerEdition::java;
    ServerPurpose purpose=ServerPurpose::normal;
    Endpoint endpoint;
    // Explicit owner assumption about registry/data mapping only; never auth.
    bool assume_vanilla_779=false;
    std::string display_name{};
};
bool valid_server_display_name(const std::string&);
inline const std::string& server_display_name(const ServerProfile& p){return !p.display_name.empty()?p.display_name:p.purpose==ServerPurpose::fixture?p.id:p.endpoint.host;}
// Local configuration only, no connection or credential/authorization state.
// "fixture" is restricted to the existing private numeric endpoint policy;
// "normal" never grants gameplay/auth access. UI must select explicitly.
class ServerProfiles {
    std::vector<ServerProfile> entries_;
public:
    bool load(std::istream&);
    bool write(std::ostream&)const;
    bool upsert(const ServerProfile&);
    bool erase(const std::string& id);
    bool load_local(const std::string& path,bool& missing);
    bool save_local(const std::string& path)const;
    const std::vector<ServerProfile>& entries()const{return entries_;}
    const ServerProfile* find(const std::string& id)const;
};
}
