#pragma once
#include "resource_pack_local.hpp"
#include <map>
#include <set>
namespace mc {
// This catalog only admits actual known nonmusical Java 779/778 sound events.
// A single direct replace:true, non-streaming short sample can be represented
// exactly by the existing local PCM overlay. Appending/weighted/alias forms
// remain explicit unsupported rather than being silently flattened.
struct LocalEffectPlan {std::map<std::string,std::string> replacements;std::set<std::string> unavailable,definitions;size_t unsupported=0;};
bool known_local_effect_event(const std::string&);
bool plan_local_effect_definitions(const std::vector<const LocalResourcePack*>&,LocalEffectPlan&);
}
