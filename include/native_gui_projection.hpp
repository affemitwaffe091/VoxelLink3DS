#pragma once
#include "native_item_projection.hpp"
namespace mc {
struct NativeGuiReport {unsigned sprites=0,unsupported=0;uint64_t png_bytes=0;};
// Authorized local vanilla and explicitly selected immutable pack layers only.
// Matching GUI sprites up to256x256, lazy runtime decoding. No executable UI.
bool project_native_gui_sprites(NativeAssetArchive&,uint32_t,ResourceProgress&,std::vector<uint8_t>&,NativeGuiReport&);
}
