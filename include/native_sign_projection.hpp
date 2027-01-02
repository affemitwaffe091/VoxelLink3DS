#pragma once
#include "native_item_projection.hpp"
namespace mc {
// Bounded on-device projection of matching owner-authorized official font
// sheet into private world sign glyphs and factual state facings.
bool project_native_sign_catalog(NativeAssetArchive& archive,uint32_t protocol,ResourceProgress& progress,std::vector<uint8_t>& out);
bool project_native_sign_catalog(const std::string& jar,uint32_t protocol,ResourceProgress& progress,std::vector<uint8_t>& out);
}
