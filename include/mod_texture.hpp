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
// Server resource pack projection: bounded square 16/32/64/128 px PNGs
// resampled to the native 16x16 atlas. No interlacing or animation.
constexpr size_t pack_png_max_bytes=512*1024;
bool decode_pack_png16(const uint8_t*,size_t,ModTexturePixels&);
struct PlayerSkinPixels {std::array<uint8_t,64*64*4> rgba{};unsigned height=0;};
bool decode_player_skin_png(const uint8_t*,size_t,PlayerSkinPixels&);
// Exact decoded actor texture sheet, up to 128x128. Caller owns heap storage.
// No arbitrary PNG dimensions or new codec paths.
struct ActorSheetPixels {std::array<uint8_t,128*128*4> rgba{};unsigned width=0,height=0;};
bool decode_actor_sheet_png(const uint8_t*,size_t,ActorSheetPixels&);
// Separate local model sheet mode for large exact entity textures; existing actor
// and resource-pack decoder bounds remain unchanged. Heap allocate.
struct ModelSheetPixels {std::array<uint8_t,256*256*4> rgba{};unsigned width=0,height=0;};
bool decode_model_sheet_png(const uint8_t*,size_t,ModelSheetPixels&);
// Separate bounded tall bitmap font sheet mode. Caller heap owns storage.
struct FontSheetPixels {std::array<uint8_t,256*1024*4> rgba{};unsigned width=0,height=0;};
bool decode_font_sheet_png(const uint8_t*,size_t,FontSheetPixels&);
// Exact 16/32-pixel-wide original animated vertical texture strip, at most
// 1024 rows / 128 KiB RGBA. No arbitrary dimensions or executable metadata.
struct TextureStripPixels {std::array<uint8_t,32*1024*4> rgba{};unsigned width=0,height=0;};
bool decode_texture_strip_png(const uint8_t*,size_t,TextureStripPixels&);
// Bounded reader for an already-open, approved local catalog resource.
// Does not resolve filesystem paths or download. Caller owns stream.
bool load_mod_png16(std::istream&,ModTexturePixels&);
}
