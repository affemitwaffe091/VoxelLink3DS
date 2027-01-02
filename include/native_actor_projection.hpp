#pragma once
#include "native_item_projection.hpp"
namespace mc {
// Off-main-thread exact-version official client source; emits private VAE1
// result with bounded geometry and texture sheets. No executable assets.
struct NativeActorProjectionReport {unsigned actors=0,armor=0,tiles=0;};
bool project_native_actor_catalog(NativeAssetArchive& archive,uint32_t protocol,ResourceProgress& progress,std::vector<uint8_t>& out,NativeActorProjectionReport& report);
bool project_native_actor_catalog(const std::string& jar,uint32_t protocol,ResourceProgress& progress,
                                  std::vector<uint8_t>& out,NativeActorProjectionReport& report);
}
