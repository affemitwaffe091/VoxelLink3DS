#pragma once
#include <cstdint>
#include <string>
namespace mc {
struct Endpoint {std::string host; uint16_t port=25565; bool explicit_port=true;};
// Bounds input and only permits DNS-style names and IPv4. IPv6 intentionally unsupported in this initial menu.
bool parse_endpoint(const std::string&,Endpoint&);
inline std::string endpoint_text(const Endpoint& e){return e.host+((e.explicit_port||e.port!=25565)?":"+std::to_string(e.port):"");}
// Local configuration only: canonical numeric private IPv4, optional port and one trailing newline.
bool parse_fixture_endpoint(const std::string&,Endpoint&);
std::string printable_preview(const std::string&,size_t max_bytes=96);
}
