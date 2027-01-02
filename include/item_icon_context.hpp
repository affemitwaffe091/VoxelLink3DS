#pragma once
#include "item_icons.hpp"
#include "world_atmosphere.hpp"
namespace mc {
// Visual local player context ONLY. A missing target, unready session or
// mismatched dimension remains unknown; never fabricate a compass heading.
ItemIconContext observed_item_icon_context(const WorldMetadata779&,const AtmosphereFrame&,
                                             std::string_view dimension,const PlayerState&,bool ready);
}
