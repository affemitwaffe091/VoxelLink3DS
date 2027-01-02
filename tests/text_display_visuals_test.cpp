#include "text_display_visuals.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace mc;
static bool glyph(const void*,uint32_t cp,VisualGlyph& out){if(cp!=0xe4)return false;out={};out.width=9;out.height=12;out.ascent=9;out.advance=10;out.rows[0]=0x103;out.rows[11]=0x1ff;return true;}
int main(){NameGlyphs fallback{};fallback['A'-32][0]=0xe0;fallback['A'-32][1]=0xa0;TextDisplayVisual v;v.text="A\xc3\xa4\nA";v.transform.position={0,1,5};v.background=0x80402010;v.opacity=128;auto base=build_text_display(v,fallback,{},glyph);assert(base.supported&&!base.partial&&!base.see_through&&base.vertices.size()>24);const auto bg=base.vertices[0];assert(std::abs(bg.a-128./255)<.001&&std::abs(bg.r-64./255)<.001);
 bool glyph_alpha=false;for(size_t i=6;i<base.vertices.size();++i)glyph_alpha|=std::abs(base.vertices[i].a-128./255)<.001;assert(glyph_alpha);
 v.style=1|2|4|8;auto special=build_text_display(v,fallback,{},glyph);assert(special.supported&&special.see_through&&special.vertices.size()>base.vertices.size()&&std::abs(special.vertices[0].a-64./255)<.001);
 v.style=8|16;assert(build_text_display(v,fallback,{},glyph).partial);v.style=0;v.line_width=8;auto wrapped=build_text_display(v,fallback,{},glyph);assert(wrapped.supported);v.opacity=0;auto hidden=build_text_display(v,fallback,{},glyph);assert(hidden.supported&&hidden.vertices.size()==6);v.opacity=255;assert(build_text_display(v,fallback,{},glyph,nullptr,12).supported&&build_text_display(v,fallback,{},glyph,nullptr,12).partial);
 v.text="";assert(build_text_display(v,fallback,{},glyph).supported&&build_text_display(v,fallback,{},glyph).vertices.empty());puts("Bounded Unicode TextDisplay glyph layout, exact style/ARGB/opacity flags, wrapping and cap PASS");}
