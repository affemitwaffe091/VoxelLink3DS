#pragma once
#include "native_item_projection.hpp"
namespace mc {
struct NativeEffectIconReport {unsigned represented=0,resampled=0;uint64_t bytes=0;};
bool project_native_effect_icons(NativeAssetArchive&,uint32_t protocol,ResourceProgress&,std::vector<uint8_t>&,NativeEffectIconReport&);
}
