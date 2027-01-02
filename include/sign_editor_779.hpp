#pragma once
#include "gameplay.hpp"
#include "wire.hpp"
#include <array>
namespace mc {
// Factual 26.4.x SignTextSlot: BACK id0, FRONT id1.
// Only exact server-directed offers are actionable in ClientSession.
struct SignEditPosition779 {BlockPos pos{};bool front=false;};
bool decode_sign_editor779(const Bytes&,SignEditPosition779&,uint32_t protocol=779);
bool encode_sign_update779(const SignEditPosition779&,const std::array<std::string,4>&,Bytes&,uint32_t protocol=779);
}
