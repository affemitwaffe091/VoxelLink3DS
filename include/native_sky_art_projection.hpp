#pragma once
#include "native_item_projection.hpp"
namespace mc {
struct NativeSkyArtReport{unsigned sheets=0,tiles=0;size_t bytes=0;};
bool project_native_sky_art(NativeAssetArchive&,uint32_t,ResourceProgress&,std::vector<uint8_t>&,NativeSkyArtReport&);
}
