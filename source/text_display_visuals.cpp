#include "text_display_visuals.hpp"
#include "actor_metadata.hpp"
#include <algorithm>
#include <cmath>
namespace mc {
namespace {
template<class Meta> auto observed_text(const Meta& m,TextDisplayVisual& out,int)->decltype(m.display_text_known,m.display_text,m.display_text_truncated,bool()){
 if(!m.display_text_known)return false;
 out.text=m.display_text;out.partial=m.display_text_truncated;return true;
}
template<class Meta> bool observed_text(const Meta&,TextDisplayVisual&,long){return false;}
VisualGlyph project(const NameGlyphs& fallback,uint32_t cp,bool valid,VisualGlyphLookup lookup,const void* context,bool& partial){
 VisualGlyph g;if(valid&&lookup&&lookup(context,cp,g)&&valid_visual_glyph(g))return g;
 const auto c=valid&&cp>=32&&cp<=126?cp:uint32_t('?');if(!valid||c!=cp)partial=true;
 g={};unsigned width=0;for(unsigned row=0;row<8;++row)for(unsigned col=0;col<8;++col)if(fallback[c-32][row]&(0x80u>>col)){g.rows[row]|=uint16_t(1u<<col);width=std::max(width,col+1);}
 g.advance=uint8_t(c==32?4:std::max(2u,width+1));return g;
}
}
bool observed_text_display779(const EntitySurvival779* meta,const EntityState& entity,Vec3 camera,TextDisplayVisual& out){
 if(!meta)return false;
 TextDisplayVisual next;if(!observed_text(*meta,next,0)||next.text.size()>4096||!display_transform779(meta,entity,camera,next.transform))return false;
 if(const auto* width=meta->scalar_metadata(24)){if(width->serializer!=1||!width->value||width->value>4096)return false;next.line_width=std::clamp<uint32_t>(width->value,8u,512u);next.partial|=width->value>512;}
 if(const auto* background=meta->scalar_metadata(25)){if(background->serializer!=1)return false;next.background=background->value;}
 if(const auto* opacity=meta->scalar_metadata(26)){if(opacity->serializer!=0||opacity->value>255)return false;next.opacity=uint8_t(opacity->value);}
 if(const auto* style=meta->scalar_metadata(27)){if(style->serializer!=0||style->value>255)return false;next.style=uint8_t(style->value);}
 out=next;return true;
}
TextDisplayMesh build_text_display(const TextDisplayVisual& display,const NameGlyphs& fallback,Vec3 camera,VisualGlyphLookup lookup,const void* context,size_t max){
 TextDisplayMesh result;result.partial=display.partial;if(!display.line_width||display.line_width>512||display.text.size()>4096||max<6)return result;max=std::min<size_t>(max,3600);
 if(display.text.empty()){result.supported=true;return result;}
 struct GlyphLine{std::vector<VisualGlyph> glyphs;unsigned width=0,ascent=8,descent=0;};std::vector<GlyphLine> lines(1);lines.reserve(8);size_t offset=0;unsigned total=0;uint32_t cp=0;bool valid=false;
 while(total<256&&next_visual_codepoint(display.text,offset,cp,valid)){
  if(valid&&(cp=='\r'||cp=='\n')){if(cp=='\r'&&offset<display.text.size()&&display.text[offset]=='\n')++offset;if(lines.size()>=8){result.partial=true;break;}lines.emplace_back();continue;}
  if(valid&&(cp<32||(cp>=127&&cp<=159))){result.partial=true;continue;}
  auto glyph=project(fallback,cp,valid,lookup,context,result.partial);
  if(lines.back().width&&lines.back().width+glyph.advance>display.line_width){if(lines.size()>=8){result.partial=true;break;}lines.emplace_back();}
  auto& line=lines.back();line.width+=glyph.advance;line.ascent=std::max<unsigned>(line.ascent,glyph.ascent);line.descent=std::max<unsigned>(line.descent,glyph.height-glyph.ascent);line.glyphs.push_back(glyph);++total;
 }
 if(offset<display.text.size())result.partial=true;
 unsigned width=0,height=0;for(auto& line:lines){width=std::max(width,line.width);height+=line.ascent+line.descent+1;}
 if(!height){result.supported=true;return result;}
 TexturedMesh mesh;constexpr double pixel=.025;auto quad=[&](double left,double bottom,double right,double top,double z,float r,float g,float b,float a){
  if(a<=0||right<=left||top<=bottom)return true;
  if(mesh.vertices.size()+6>max)return false;
  TexturedVertex q[]={{float(left*pixel),float(bottom*pixel),float(z),r,g,b,a,0,0},{float(right*pixel),float(bottom*pixel),float(z),r,g,b,a,0,0},{float(right*pixel),float(top*pixel),float(z),r,g,b,a,0,0},{float(left*pixel),float(top*pixel),float(z),r,g,b,a,0,0}};
  for(auto i:{0,1,2,0,2,3})mesh.vertices.push_back(q[i]);
  return true;};
 // Exact matching 26.4.1 metadata flag facts. Default background follows
 // Vanilla's known default (a custom local accessibility setting is not
 // implied); glyph shape/spacing remains our bounded native implementation.
 result.see_through=(display.style&2)!=0;result.partial|=bool(display.style&~31u);
 const bool shadow=(display.style&1)!=0,left_align=(display.style&8)!=0,right_align=(display.style&16)!=0;
 result.partial|=left_align&&right_align;
 const uint32_t bg=(display.style&4)?0x40000000u:display.background;const float alpha=float(bg>>24)/255.f;
 if(!quad(-double(width)*.5-1,-1,width*.5+1,height+1,-.002f,float((bg>>16)&255)/255.f,float((bg>>8)&255)/255.f,float(bg&255)/255.f,alpha))return {};
 double top=height;const float opacity=float(display.opacity)/255.f;bool exhausted=false;
 for(auto& line:lines){double x=left_align&&!right_align?-double(width)*.5:right_align&&!left_align?width*.5-line.width:-double(line.width)*.5;const double baseline=top-line.ascent;
  for(auto& glyph:line.glyphs){for(unsigned row=0;row<glyph.height&&!exhausted;++row)for(unsigned col=0;col<glyph.width&&!exhausted;){if(!(glyph.rows[row]&(1u<<col))){++col;continue;}unsigned end=col+1;while(end<glyph.width&&(glyph.rows[row]&(1u<<end)))++end;
    const double y=baseline+glyph.ascent-row;
    if(opacity>0&&mesh.vertices.size()+(shadow?12:6)>max){exhausted=true;result.partial=true;break;}
    if(shadow&&!quad(x+col+1,y-2,x+end+1,y-1,-.001f,.25f,.25f,.25f,opacity))return {};
    if(!quad(x+col,y-1,x+end,y,0,1,1,1,opacity))return {};
    col=end;}
   if(exhausted)break;
   x+=glyph.advance;
  }
  if(exhausted)break;
  top-=line.ascent+line.descent+1;
 }
 if(!transform_actor_mesh(mesh,display.transform,camera))return {};
 result.vertices.reserve(mesh.vertices.size());for(auto& v:mesh.vertices)result.vertices.push_back({v.x,v.y,v.z,v.r,v.g,v.b,v.a});result.supported=true;return result;
}
}
