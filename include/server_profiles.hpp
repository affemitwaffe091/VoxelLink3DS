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
};
// Local configuration only, no connection or credential/authorization state.
// "fixture" is restricted to the existing private numeric endpoint policy;
// "normal" never grants gameplay/auth access. UI must select explicitly.
class ServerProfiles {
    std::vector<ServerProfile> entries_;
public:
    bool load(std::istream&);
    bool write(std::ostream&)const;
    const std::vector<ServerProfile>& entries()const{return entries_;}
    const ServerProfile* find(const std::string& id)const;
};
}
