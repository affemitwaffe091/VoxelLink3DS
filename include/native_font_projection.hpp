#pragma once
#include "native_item_projection.hpp"
namespace mc {
struct NativeFontReport {unsigned glyphs=0,bitmap_providers=0,space_providers=0,unsupported_providers=0,unsupported_glyphs=0;};
// Bounded bitmap and space providers in the explicitly permitted resource
// stack, native size <=16. Unsupported provider types do not impersonate a
// universal font renderer. No TTF execution, network, or external file reads.
bool project_native_font_catalog(NativeAssetArchive&,uint32_t,ResourceProgress&,std::vector<uint8_t>&,NativeFontReport&);
}
