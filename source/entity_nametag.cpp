#include "entity_nametag.hpp"
#include <algorithm>
#include <cmath>
namespace mc {
namespace {
Vec3 plus(Vec3 a,Vec3 b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
Vec3 mul(Vec3 a,double f){return {a.x*f,a.y*f,a.z*f};}
Vec3 cross(Vec3 a,Vec3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
double len(Vec3 p){return std::sqrt(p.x*p.x+p.y*p.y+p.z*p.z);}
}
bool name_glyphs_from_bitmap(const uint8_t* bitmap,unsigned count,unsigned first,NameGlyphs& out){
 if(!bitmap||count>512||first>32||count<127-first)return false;
 NameGlyphs next{};
 for(unsigned c=32;c<127;c++)for(unsigned y=0;y<8;y++)next[c-32][y]=bitmap[(c-first)*8+y];
 out=next;return true;
}
std::vector<MeshVertex> build_entity_nametag(const NameGlyphs& font,std::string_view text,Vec3 center,Vec3 camera,size_t cap,VisualGlyphLookup lookup,const void* glyph_context){
 std::vector<MeshVertex> result;
 if(text.empty()||cap<12||cap>4096)return result;
 const auto base=plus(center,mul(camera,-1.));const auto distance=len(base);
 if(!std::isfinite(distance)||distance<.5||distance>16.)return result;
 auto normal=mul(base,-1./distance);Vec3 right={normal.z,0,-normal.x};
 const double horiz=len(right);if(horiz<.01)return result;right=mul(right,1./horiz);
 auto up=cross(normal,right);
 std::array<VisualGlyph,24> chars{};unsigned count=0,width=0,max_ascent=8,max_descent=0;size_t offset=0;uint32_t cp=0;bool valid=false;
 while(count<chars.size()&&next_visual_codepoint(text,offset,cp,valid)){
  VisualGlyph glyph;
  if(!(valid&&lookup&&lookup(glyph_context,cp,glyph)&&valid_visual_glyph(glyph))){
   const unsigned c=valid&&cp>=32&&cp<=126?cp:unsigned('?');glyph={};
   for(unsigned y=0;y<8;++y)for(unsigned col=0;col<8;++col)if(font[c-32][y]&(0x80u>>col))glyph.rows[y]|=uint16_t(1u<<col);
  }
  chars[count++]=glyph;width+=glyph.advance;max_ascent=std::max<unsigned>(max_ascent,glyph.ascent);max_descent=std::max<unsigned>(max_descent,glyph.height-glyph.ascent);
 }
 if(!count)return result;
 const double scale=std::min(.032,2.1/(width+2.));
 const auto quad=[&](double x,double y,double w,double h,float shade,double offset){
  if(result.size()+6>cap)return false;
  auto point=[&](double a,double b){return plus(plus(plus(base,mul(normal,offset)),mul(right,a)),mul(up,b));};
  const Vec3 q[]={point(x,y),point(x+w,y),point(x+w,y+h),point(x,y+h)};
  for(unsigned i:{0u,1u,2u,0u,2u,3u}){auto p=q[i];result.push_back({float(p.x),float(p.y),float(p.z),shade,shade,shade,1});}
  return true;
 };
 double x=-width*scale*.5;
 if(!quad(x-scale,-scale,scale*(width+2),scale*(max_ascent+max_descent+2),.065f,0.))return {};
 for(unsigned n=0;n<count;n++){
  const auto& glyph=chars[n];
  for(unsigned y=0;y<glyph.height;y++)for(unsigned col=0;col<glyph.width;){
   if(!(glyph.rows[y]&(1u<<col))){++col;continue;}
   unsigned end=col+1;while(end<glyph.width&&(glyph.rows[y]&(1u<<end)))++end;
   if(!quad(x+col*scale,(int(max_descent)+int(glyph.ascent)-1-int(y))*scale,(end-col)*scale,scale,.96f,.003)){return {};}
   col=end;
  }
  x+=glyph.advance*scale;
 }
 return result;
}
}
