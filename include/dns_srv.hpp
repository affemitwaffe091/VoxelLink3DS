#pragma once
#include "app_endpoint.hpp"
#include <vector>
namespace mc {
struct SrvRecord { uint16_t priority=0,weight=0,port=0;std::string target; };
enum class SrvResult { unavailable, absent, found, refused, malformed };
bool build_srv_query(const std::string& server,uint16_t transaction,std::vector<uint8_t>& out);
SrvResult parse_srv_response(const std::vector<uint8_t>& data,const std::string& server,uint16_t transaction,std::vector<SrvRecord>& records);
bool choose_srv(const std::vector<SrvRecord>& records,uint32_t random_value,Endpoint& out);
// Uses the current OS-configured resolver, never hardcoded public DNS.
// Called only for an explicitly selected endpoint lacking an explicit port.
SrvResult resolve_minecraft_srv(const Endpoint& requested,Endpoint& transport,int timeout_ms=1000);
}
