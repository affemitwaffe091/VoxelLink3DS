#pragma once
#include "player_skin.hpp"
#include <array>
#include <set>
#include <vector>
namespace mc {
using SkinUuid=std::array<uint8_t,16>;
struct RankedSkinRequest {double distance=0;SkinUuid uuid{};PlayerSkinRequest request;};
struct SkinResidencyPlan {std::vector<std::pair<SkinUuid,PlayerSkinRequest>> desired;std::set<std::string> wanted;};
std::string skin_identity(const PlayerSkinRequest&);
// Bounded nearest-first distinct texture residency. Multiple UUIDs sharing
// the same verified source+shape use the same physical atlas slot. Local
// player is admitted first via a negative rank, not UUID sort order.
SkinResidencyPlan plan_skin_residency(std::vector<RankedSkinRequest>,unsigned slots,unsigned players=32);
}
