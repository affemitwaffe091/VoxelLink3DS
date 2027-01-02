#include "visual_glyphs.hpp"
#include "entity_nametag.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
static bool glyph(const void*,uint32_t cp,VisualGlyph& out){if(cp!=0xe4&&cp!=0x1f642)return false;out={};out.width=9;out.height=12;out.ascent=9;out.advance=10;out.rows[0]=0x103;out.rows[11]=0x1ff;return true;}
int main(){
 size_t pos=0;uint32_t cp=0;bool valid=false;
 const std::string_view text="A\xc3\xa4\xf0\x9f\x99\x82Z\xed\xa0\x80Q";
 assert(next_visual_codepoint(text,pos,cp,valid)&&valid&&cp==65);assert(next_visual_codepoint(text,pos,cp,valid)&&valid&&cp==0xe4);assert(next_visual_codepoint(text,pos,cp,valid)&&valid&&cp==0x1f642);assert(next_visual_codepoint(text,pos,cp,valid)&&valid&&cp=='Z');
 for(int i=0;i<3;i++)assert(next_visual_codepoint(text,pos,cp,valid)&&!valid&&cp==0xfffd);
 assert(next_visual_codepoint(text,pos,cp,valid)&&valid&&cp=='Q');assert(!next_visual_codepoint(text,pos,cp,valid));
 VisualGlyph g;assert(glyph(nullptr,0xe4,g)&&valid_visual_glyph(g));g.rows[15]=1;assert(!valid_visual_glyph(g));
 NameGlyphs font{};auto mesh=build_entity_nametag(font,"\xc3\xa4\xf0\x9f\x99\x82",{0,1,3},{},1800,glyph);assert(mesh.size()>6);
 auto unsupported=build_entity_nametag(font,"\xc3\xa4\xf0\x9f\x99\x82",{0,1,3},{},1800);assert(unsupported.size()==6);assert(build_entity_nametag(font,"\xc3\xa4",{0,1,3},{},12,glyph).empty());
 puts("Strict UTF-8 scalar iteration, bounded glyph masks and observed Unicode nametag geometry PASS");
}
