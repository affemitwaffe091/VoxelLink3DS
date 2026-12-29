#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <istream>
namespace mc {
constexpr size_t mod_png16_max_bytes = 64 * 1024;
constexpr size_t mod_png16_work_budget = 128 * 1024;
using ModTexturePixels = std::array<uint8_t,16*16*4>;
// Decode only 16x16, non-interlaced, 8-bit RGB/RGBA/gray/gray-alpha,
// packed 1/2/4-bit grayscale/indexed and 8-bit indexed. Output is
// unpremultiplied RGBA in top-down scanline order. No color transforms,
// animation, arbitrary scaling, external resources or file access.
// On any failure, including resource exhaustion, output remains unchanged.
bool decode_mod_png16(const uint8_t* input,size_t size,ModTexturePixels& output);
// Bounded reader for an already-open, approved local catalog resource.
// Does not resolve filesystem paths or download. Caller owns stream.
bool load_mod_png16(std::istream&,ModTexturePixels&);
}
