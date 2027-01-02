#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
namespace mc {
// Visual text only: no interpretation of actions or executable formatting.
// Rows are left-to-right low bits, dimensions/advance in common font units.
struct VisualGlyph {std::array<uint16_t,16> rows{};uint8_t width=8,height=8,ascent=8,advance=8;};
using VisualGlyphLookup=bool(*)(const void*,uint32_t,VisualGlyph&);
// Adapter for optional owner-local bitmap font catalog; null/missing glyph
// leaves the existing bounded ASCII fallback intact.
bool bitmap_visual_glyph(const void* catalog,uint32_t codepoint,VisualGlyph&) noexcept;
bool valid_visual_glyph(const VisualGlyph&) noexcept;
// Consume exactly one Unicode scalar; invalid sequence consumes one byte,
// replacement is explicit and never skips the next valid character.
bool next_visual_codepoint(std::string_view,std::size_t& offset,uint32_t& codepoint,bool& valid) noexcept;
}
