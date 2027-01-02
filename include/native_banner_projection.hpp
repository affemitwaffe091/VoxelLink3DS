#pragma once
#include "native_item_projection.hpp"
namespace mc {
// Both private pattern cloth faces and factual dye-state catalog; atomically
// replaced only after fully verified authorized source projection.
bool project_native_banner_catalog(NativeAssetArchive& archive,uint32_t protocol,ResourceProgress& progress,std::vector<uint8_t>& patterns,std::vector<uint8_t>& dyes);
bool project_native_banner_catalog(const std::string& jar,uint32_t protocol,ResourceProgress& progress,
                                   std::vector<uint8_t>& patterns,std::vector<uint8_t>& dyes);
}
