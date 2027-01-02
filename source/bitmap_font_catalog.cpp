#include "bitmap_font_catalog.hpp"
#include <algorithm>
#include <cstring>
namespace mc {
namespace {bool scalar(uint32_t c){return c&&c<=0x10ffff&&!(c>=0xd800&&c<=0xdfff);}uint32_t le(const uint8_t* v,unsigned n){uint32_t r=0;for(unsigned i=0;i<n;++i)r|=uint32_t(v[i])<<(8*i);return r;}}
bool BitmapFontCatalog::load(std::istream& in,uint32_t protocol){uint8_t h[12];if(protocol!=779||!in.read(reinterpret_cast<char*>(h),12)||std::memcmp(h,"VGF1",4)||le(h+4,4)!=protocol)return false;unsigned count=le(h+8,4);if(!count||count>4096)return false;std::vector<BitmapGlyph> next;next.reserve(count);uint32_t last=0;
 for(unsigned i=0;i<count;++i){uint8_t b[8];if(!in.read(reinterpret_cast<char*>(b),8))return false;BitmapGlyph g;g.codepoint=le(b,4);g.width=b[4];g.height=b[5];g.ascent=b[6];g.advance=b[7];if(!scalar(g.codepoint)||g.codepoint<=last||g.width>16||g.height>16||g.ascent>g.height||g.advance>32||(!g.width!=!g.height))return false;for(unsigned y=0;y<g.height;++y){uint8_t v[2];if(!in.read(reinterpret_cast<char*>(v),2))return false;g.rows[y]=le(v,2);if(uint32_t(g.rows[y])>>g.width)return false;}last=g.codepoint;next.push_back(g);}
 if(in.peek()!=std::char_traits<char>::eof())return false;
 glyphs_.swap(next);return true;}
bool BitmapFontCatalog::covers(const BitmapFontCatalog& baseline)const{for(const auto& glyph:baseline.glyphs_)if(!lookup(glyph.codepoint))return false;return true;}
const BitmapGlyph* BitmapFontCatalog::lookup(uint32_t codepoint)const{auto p=std::lower_bound(glyphs_.begin(),glyphs_.end(),codepoint,[](const BitmapGlyph& g,uint32_t c){return g.codepoint<c;});return p!=glyphs_.end()&&p->codepoint==codepoint?&*p:nullptr;}
}
