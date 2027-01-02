#pragma once
#include "mesh.hpp"
#include "gameplay.hpp"
#include "visual_glyphs.hpp"
#include <array>
#include <string_view>
namespace mc {
using NameGlyphs=std::array<std::array<uint8_t,8>,95>;
bool name_glyphs_from_bitmap(const uint8_t* bitmap,unsigned count,unsigned first,NameGlyphs& out);
std::vector<MeshVertex> build_entity_nametag(const NameGlyphs&,std::string_view text,Vec3 center,Vec3 camera,
                                            size_t vertex_budget=1800,VisualGlyphLookup lookup=nullptr,const void* glyph_context=nullptr);
}
