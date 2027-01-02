#include "visual_glyphs.hpp"
#include "bitmap_font_catalog.hpp"
namespace mc {
bool bitmap_visual_glyph(const void* catalog,uint32_t codepoint,VisualGlyph& out)noexcept{
 if(!catalog)return false;
 const auto* glyph=static_cast<const BitmapFontCatalog*>(catalog)->lookup(codepoint);if(!glyph)return false;
 VisualGlyph next;next.width=glyph->width;next.height=glyph->height;next.ascent=glyph->ascent;next.advance=glyph->advance;next.rows=glyph->rows;
 if(!valid_visual_glyph(next))return false;
 out=next;return true;
}
}
