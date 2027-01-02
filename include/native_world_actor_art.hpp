#pragma once
#include "native_item_projection.hpp"
namespace mc {
struct NativeWorldActorArtReport {unsigned paintings=0,tiles=0;size_t bytes=0;};
bool project_native_world_actor_art(NativeAssetArchive&,uint32_t,ResourceProgress&,
                                    std::vector<uint8_t>&,NativeWorldActorArtReport&);
}
