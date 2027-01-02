#pragma once
#include "native_item_projection.hpp"
namespace mc {
struct NativeItemStyleReport {unsigned items=0,styles=0,tiles=0,trim_styles=0,dye_styles=0,potion_styles=0,unsupported=0;uint64_t bytes=0;};
bool project_native_item_styles(NativeAssetArchive&,uint32_t protocol,ResourceProgress&,std::vector<uint8_t>&,NativeItemStyleReport&);
}
