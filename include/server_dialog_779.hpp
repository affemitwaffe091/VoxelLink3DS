#pragma once
#include "wire.hpp"
#include <string>
#include <vector>
namespace mc {
// Bounded inert server notice projection. No custom action, command, URL,
// confirmation/terms acceptance or client input is sent by this subsystem.
struct ServerDialog779 {
    uint64_t revision=0,connection_generation=0;
    bool supported=false,escape_allowed=false,close_button_allowed=false;
    std::string title,body,close_label,limitation;
};
using DialogComponentDecoder779=bool(*)(const Bytes&,size_t&,std::string&);
// Actual direct dialog NBT (context-free config or inline play/registry data).
// Invalid/malformed data leaves output unchanged. Known but unsupported
// dialogs retain a truthful limitation; no input/action capability is claimed.
bool decode_server_dialog779(const Bytes&,ServerDialog779&,DialogComponentDecoder779);
}
