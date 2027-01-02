#pragma once
#include "native_item_projection.hpp"
namespace mc {
struct NativeMapReport {unsigned backgrounds=0,decorations=0,resampled=0;uint64_t bytes=0;};
bool project_native_map_art(NativeAssetArchive&,uint32_t protocol,ResourceProgress&,std::vector<uint8_t>&,NativeMapReport&);
}
