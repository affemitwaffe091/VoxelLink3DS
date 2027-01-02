#include "visual_glyphs.hpp"
namespace mc {
bool valid_visual_glyph(const VisualGlyph& g)noexcept{
 if(g.width>16||g.height>16||g.ascent>g.height||g.advance>32||(!g.width!=!g.height))return false;
 const unsigned mask=g.width==16?65535u:(1u<<g.width)-1u;
 for(unsigned y=0;y<16;++y){if((y>=g.height&&g.rows[y])||(g.rows[y]&~mask))return false;}
 return true;
}
bool next_visual_codepoint(std::string_view text,size_t& offset,uint32_t& cp,bool& valid)noexcept{
 if(offset>=text.size())return false;
 const auto first=uint8_t(text[offset++]);cp=0xfffd;valid=false;
 if(first<0x80){cp=first;valid=true;return true;}
 const unsigned n=first>=0xc2&&first<=0xdf?2:first>=0xe0&&first<=0xef?3:first>=0xf0&&first<=0xf4?4:0;
 if(!n||n-1>text.size()-offset)return true;
 uint32_t v=first&((1u<<(7-n))-1u);
 for(unsigned k=1;k<n;++k){const auto b=uint8_t(text[offset+k-1]);if((b&0xc0)!=0x80)return true;v=(v<<6)|(b&0x3f);}
 if((n==2&&v<0x80)||(n==3&&v<0x800)||(n==4&&v<0x10000)||(v>=0xd800&&v<=0xdfff)||v>0x10ffff)return true;
 offset+=n-1;cp=v;valid=true;return true;
}
}
