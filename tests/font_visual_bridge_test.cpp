#include "visual_glyphs.hpp"
#include "bitmap_font_catalog.hpp"
#include "entity_nametag.hpp"
#include <cassert>
#include <sstream>
#include <cstdio>
using namespace mc;
static void le(std::string& s,uint32_t n,unsigned count){for(unsigned i=0;i<count;++i)s.push_back(char(n>>(8*i)));}
int main(){
 std::string bytes="VGF1";le(bytes,779,4);le(bytes,2,4);
 le(bytes,32,4);bytes.append({char(0),char(0),char(0),char(4)});
 le(bytes,0xe4,4);bytes.append({char(9),char(12),char(9),char(10)});
 for(unsigned row=0;row<12;++row)le(bytes,row==0?0x103:row==11?0x1ff:0,2);
 BitmapFontCatalog catalog;std::istringstream in(bytes);assert(catalog.load(in,779));VisualGlyph glyph;
 assert(bitmap_visual_glyph(&catalog,32,glyph)&&glyph.width==0&&glyph.advance==4);
 assert(bitmap_visual_glyph(&catalog,0xe4,glyph)&&glyph.ascent==9&&glyph.rows[11]==0x1ff);
 assert(!bitmap_visual_glyph(nullptr,0xe4,glyph)&&!bitmap_visual_glyph(&catalog,0x1f642,glyph));
 NameGlyphs ascii{};auto mesh=build_entity_nametag(ascii,"\xc3\xa4",{0,1,3},{},1800,bitmap_visual_glyph,&catalog);
 assert(mesh.size()>6);auto missing=build_entity_nametag(ascii,"\xf0\x9f\x99\x82",{0,1,3},{},1800,bitmap_visual_glyph,&catalog);assert(missing.size()==6);
 puts("VGF1 production catalog to world glyph bridge: space/Unicode mask/ascent and unknown fallback PASS");
}
