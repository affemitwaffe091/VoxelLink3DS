#pragma once
#include "native_item_projection.hpp"
namespace mc {
struct NativeArmorTrimReport {unsigned patterns=0,palettes=0;size_t bytes=0;};
bool project_native_armor_trims(NativeAssetArchive&,uint32_t protocol,ResourceProgress&,
                                 std::vector<uint8_t>&,NativeArmorTrimReport&);
}
