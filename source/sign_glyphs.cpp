#include "sign_glyphs.hpp"
#include <algorithm>
#include <cmath>
namespace mc {
namespace {
bool u8(std::istream& i,uint8_t& v){int x=i.get();if(x<0)return false;v=uint8_t(x);return true;}
bool u16(std::istream& i,uint16_t& v){uint8_t a,b;if(!u8(i,a)||!u8(i,b))return false;v=uint16_t(a|(unsigned(b)<<8));return true;}
bool u32(std::istream& i,uint32_t& v){uint16_t a,b;if(!u16(i,a)||!u16(i,b))return false;v=uint32_t(a)|(uint32_t(b)<<16);return true;}
using P=std::array<double,3>;
P add(P a,P b){for(unsigned i=0;i<3;i++)a[i]+=b[i];return a;}
P sub(P a,P b){for(unsigned i=0;i<3;i++)a[i]-=b[i];return a;}
P mul(P a,double k){for(auto& x:a)x*=k;return a;}
double dot(P a,P b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
P cross(P a,P b){return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};}
double len(P a){return std::sqrt(dot(a,a));}
struct Plane{P center{},right{},normal{};double width=0,height=0,area=0;};
bool board(const std::vector<AtlasGeometryElement>& elems,P wanted,Plane& best){
 for(auto& e:elems)for(int axis:{0,1,2})for(int dir:{-1,1}){
  const unsigned face=axis*2+(dir>0);if(!e.faces[face].tile)continue;
  const int u=(axis+1)%3,v=(axis+2)%3;P qs[4]{};
  const double scale=e.precise_pos?256.:16.;
  P lo{},hi{};for(unsigned i=0;i<3;i++){lo[i]=(e.precise_pos?e.from_q4[i]:e.from[i])/scale;hi[i]=(e.precise_pos?e.to_q4[i]:e.to[i])/scale;}
  for(auto& q:qs)q[axis]=dir>0?hi[axis]:lo[axis];
  qs[0][u]=qs[3][u]=lo[u];qs[1][u]=qs[2][u]=hi[u];
  qs[0][v]=qs[1][v]=lo[v];qs[2][v]=qs[3][v]=hi[v];
  if(!e.transformed.empty()){
   if(e.transformed.size()!=24)continue;
   for(unsigned k=0;k<4;k++)for(unsigned j=0;j<3;j++)qs[k][j]=e.transformed[face*4+k][j]/256.;
  }
  auto n=mul(cross(sub(qs[1],qs[0]),sub(qs[3],qs[0])),dir);double area=len(n);if(area<.04||area<=best.area)continue;
  n=mul(n,1/area);if(std::abs(n[1])>.03||dot(n,wanted)<.8)continue;
  const P right={n[2],0,-n[0]};double minx=dot(qs[0],right),maxx=minx,miny=qs[0][1],maxy=miny;P center{};
  for(auto q:qs){minx=std::min(minx,dot(q,right));maxx=std::max(maxx,dot(q,right));miny=std::min(miny,q[1]);maxy=std::max(maxy,q[1]);center=add(center,q);}
  if(maxx-minx<.25||maxy-miny<.12)continue;
  best={mul(center,.25),right,n,maxx-minx,maxy-miny,area};
 }
 return best.area>0;
}
std::array<float,3> ink(std::string_view c){
 // Independent bounded RGB approximation; not original dye shader.
 if(c=="white")return {.9f,.9f,.9f};
 if(c=="red")return {.65f,.1f,.1f};
 if(c=="blue")return {.1f,.2f,.65f};
 if(c=="green"||c=="lime")return {.1f,.55f,.15f};
 if(c=="yellow"||c=="orange")return {.8f,.55f,.08f};
 if(c=="purple"||c=="magenta")return {.5f,.15f,.6f};
 if(c=="cyan"||c=="light_blue")return {.15f,.55f,.65f};
 if(c=="pink")return {.8f,.4f,.55f};
 if(c=="brown")return {.4f,.2f,.08f};
 if(c=="gray"||c=="light_gray")return {.35f,.35f,.35f};
 return {.02f,.02f,.02f};
}
}
bool SignGlyphCatalog::load(std::istream& in,uint32_t expected){
 char h[4];uint32_t protocol;uint16_t n;
 if(!expected||!in.read(h,4)||h[0]!='V'||h[1]!='S'||h[2]!='G'||h[3]!='1'||!u32(in,protocol)||protocol!=expected||!u16(in,n)||!n||n>2048)return false;
 SignGlyphCatalog next;
 for(auto& row:next.rows_)for(auto& b:row)if(!u8(in,b))return false;
 next.states_.resize(n);
 for(auto& s:next.states_)if(!u16(in,s.id)||!s.id||!u8(in,s.direction)||s.direction>15)return false;
 for(std::size_t i=1;i<next.states_.size();i++)if(next.states_[i-1].id>=next.states_[i].id)return false;
 if(in.peek()!=EOF||in.bad())return false;
 next.ready_=true;*this=std::move(next);return true;
}
unsigned SignGlyphCatalog::advance(unsigned c)const{
 if(c==32)return 4;
 unsigned w=0;for(auto row:glyph(c))for(unsigned x=0;x<8;x++)if(row&(1u<<x))w=std::max(w,x+1);
 return std::max(2u,w+1);
}
int SignGlyphCatalog::facing(BlockState state)const{
 auto it=std::lower_bound(states_.begin(),states_.end(),state,[](const State& a,BlockState b){return a.id<b;});
 return it!=states_.end()&&it->id==state?it->direction:-1;
}
SignGlyphMesh build_sign_glyph_mesh(const SignGlyphCatalog& font,BlockState state,const SignVisual& sign,bool back,const std::vector<AtlasGeometryElement>& elems,double ox,double oy,double oz,std::size_t max,VisualGlyphLookup lookup,const void* glyph_context){
 SignGlyphMesh out;
 const int facing=font.facing(state);const auto& text=back?sign.back:sign.front;
 if(!font.ready()||facing<0||!text.present||!std::isfinite(ox)||!std::isfinite(oy)||!std::isfinite(oz))return out;
 double a=facing*3.14159265358979323846/8.;P wanted={-std::sin(a),0,std::cos(a)};if(back)wanted=mul(wanted,-1);
 Plane p;if(!board(elems,wanted,p))return out;
 out.supported=true;out.partial=text.partial;max=std::min<std::size_t>(max,4800);
 auto color=ink(text.color);const P base=add(add(p.center,{ox,oy,oz}),mul(p.normal,.002));
 const P up{0,1,0};const double step=p.height/40.;
 for(unsigned line=0;line<4;line++){
  std::array<VisualGlyph,32> chars{};unsigned width=0,count=0,max_ascent=8,max_descent=0;size_t offset=0;
  const auto& line_text=text.messages[line];uint32_t cp=0;bool valid=false;
  while(count<chars.size()&&next_visual_codepoint(line_text,offset,cp,valid)){
   VisualGlyph glyph;bool projected=valid&&lookup&&lookup(glyph_context,cp,glyph)&&valid_visual_glyph(glyph);
   if(!projected){
    unsigned ch=valid&&cp>=32&&cp<=126?cp:unsigned('?');if(ch!=cp||!valid)out.partial=true;
    glyph={};const auto& rows=font.glyph(ch);for(unsigned y=0;y<8;++y)glyph.rows[y]=rows[y];glyph.advance=uint8_t(font.advance(ch));
   }
   chars[count++]=glyph;width+=glyph.advance;max_ascent=std::max<unsigned>(max_ascent,glyph.ascent);max_descent=std::max<unsigned>(max_descent,glyph.height-glyph.ascent);
  }
  if(offset<line_text.size())out.partial=true;
  const double vertical=step*8./(max_ascent+max_descent);const double s=std::min(vertical,p.width*.9/std::max(1u,width));double x=-double(width)*s*.5;
  for(unsigned n=0;n<count;++n){const auto& glyph=chars[n];
   for(unsigned row=0;row<glyph.height;row++)for(unsigned col=0;col<glyph.width;){
    if(!(glyph.rows[row]&(1u<<col))){++col;continue;}
    unsigned end=col+1;while(end<glyph.width&&(glyph.rows[row]&(1u<<end)))++end;
    if(out.vertices.size()+6>max){out.vertices.clear();out.supported=false;out.partial=true;return out;}
    const double y=p.height*.45-line*10*step-(max_ascent-glyph.ascent+row)*vertical;
    const P A=add(add(base,mul(p.right,x+col*s)),mul(up,y));
    const P B=add(add(base,mul(p.right,x+end*s)),mul(up,y));
    const P C=add(B,mul(up,-vertical));const P D=add(A,mul(up,-vertical));
    for(auto q:{A,C,B,A,D,C})out.vertices.push_back({float(q[0]),float(q[1]),float(q[2]),color[0],color[1],color[2],1});
    col=end;
   }
   x+=glyph.advance*s;
  }
 }
 return out;
}
}
