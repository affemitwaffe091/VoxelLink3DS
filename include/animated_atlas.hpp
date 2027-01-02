#pragma once
#include "atlas.hpp"
#include <array>
namespace mc {
struct TexturePatchRange{std::size_t offset=0,bytes=0;};
struct TexturePatchSpans{std::array<TexturePatchRange,4> rows{};unsigned count=0;};
enum class TexturePatchStatus {ok,invalid,cache_failure};
// Existing 16px tile and gutters only, immutable CPU atlas layout. Output
// is the already-packed PICA RGBA8 texture; untouched texels stay identical.
bool pack_pica_atlas_tile_rgba8(const TextureAtlas&,std::uint32_t id,const std::uint8_t* rgba,
 std::size_t rgba_bytes,std::uint8_t* texture,std::size_t texture_bytes,TexturePatchSpans&);
}
