#include "map_visuals.hpp"
#include <algorithm>
#include <cmath>
namespace mc {
bool map_color779(uint8_t packed,std::array<uint8_t,4>& rgba)noexcept{
 struct Color{uint32_t rgb;bool assigned;};static constexpr Color colors[]={
#include "map_colors_779.inc"
 };
 static constexpr unsigned brightness[]={180,220,255,135};const unsigned base=packed>>2,shade=brightness[packed&3];
 if(!colors[base].assigned)return false;
 if(!base){rgba={0,0,0,0};return true;}
 const auto rgb=colors[base].rgb;rgba={uint8_t(((rgb>>16)&255)*shade/255),uint8_t(((rgb>>8)&255)*shade/255),uint8_t((rgb&255)*shade/255),255};return true;
}
void build_map_visual779(const std::array<uint8_t,map_visual_pixels>& colors,const std::bitset<map_visual_pixels>& known,MapVisualPixels& out)noexcept{
 out.known=known;out.opaque=out.transparent=out.invalid=0;out.rgba.fill(0);
 for(size_t i=0;i<map_visual_pixels;++i)if(known.test(i)){
  std::array<uint8_t,4> rgba{};if(!map_color779(colors[i],rgba)){++out.invalid;continue;}
  std::copy(rgba.begin(),rgba.end(),out.rgba.begin()+i*4);if(rgba[3])++out.opaque;else ++out.transparent;
 }
}
bool map_marker_position779(int x,int y,unsigned rotation,float& px,float& py)noexcept{
 if(x< -128||x>127||y< -128||y>127||rotation>15)return false;
 px=(x+128)*.5f;py=(y+128)*.5f;return true;
}
namespace {
bool valid_sprite(const MapSpriteView& s,unsigned max)noexcept{return s.rgba&&s.width&&s.height&&s.width<=max&&s.height<=max&&s.bytes==size_t(s.width)*s.height*4;}
void composite(uint8_t* dest,const uint8_t* source)noexcept{const unsigned a=source[3];for(unsigned c=0;c<3;++c)dest[c]=uint8_t((source[c]*a+dest[c]*(255-a)+127)/255);dest[3]=255;}
}
void compose_map_presentation779(const MapVisualPixels& map,const std::vector<MapVisualMarker>& markers,MapPresentedPixels& output,
                                  MapBackgroundLookup background,MapDecorationLookup decoration,const void* context)noexcept{
 MapSpriteView plain{},checker{};const bool have_plain=background&&background(false,plain,context)&&valid_sprite(plain,128),have_checker=background&&background(true,checker,context)&&valid_sprite(checker,128);
 output.markers=output.unsupported_markers=0;
 for(unsigned y=0;y<128;++y)for(unsigned x=0;x<128;++x){const size_t index=y*128+x;auto* p=output.rgba.data()+index*4;
  if(map.known.test(index)){p[0]=226;p[1]=212;p[2]=174;p[3]=255;}else{const bool stripe=((x/8)^(y/8))&1;p[0]=stripe?201:212;p[1]=stripe?188:199;p[2]=stripe?158:169;p[3]=255;}
  const auto* art=map.known.test(index)?(have_plain?&plain:nullptr):(have_checker?&checker:nullptr);
  if(art){const unsigned sx=x*art->width/128,sy=y*art->height/128;composite(p,art->rgba+(sy*art->width+sx)*4);}
  if(map.known.test(index))composite(p,map.rgba.data()+index*4);
 }
 // The protocol order remains deliberate; no guessed icon for an unknown
 // type. Actual server markers can overlay unexplored background pixels.
 for(size_t n=0;n<markers.size()&&n<128;++n){const auto& m=markers[n];MapSpriteView sprite{};float x,y;
  if(!map_marker_position779(m.x,m.y,m.rotation,x,y)||!decoration||!decoration(m.type,sprite,context)||!valid_sprite(sprite,16)){++output.unsupported_markers;continue;}
  const double angle=double(m.rotation)*3.14159265358979323846/8.,c=std::cos(angle),s=std::sin(angle);const int radius=int(std::ceil(std::hypot(sprite.width,sprite.height)*.5));
  const int left=std::max(0,int(std::floor(x))-radius),right=std::min(127,int(std::ceil(x))+radius),top=std::max(0,int(std::floor(y))-radius),bottom=std::min(127,int(std::ceil(y))+radius);
  for(int py=top;py<=bottom;++py)for(int px=left;px<=right;++px){const double dx=px+.5-x,dy=py+.5-y;const int sx=int(std::floor(dx*c+dy*s+sprite.width*.5)),sy=int(std::floor(-dx*s+dy*c+sprite.height*.5));
   if(sx<0||sy<0||sx>=int(sprite.width)||sy>=int(sprite.height))continue;
   composite(output.rgba.data()+(py*128+px)*4,sprite.rgba+(sy*sprite.width+sx)*4);}
  ++output.markers;
 }
 if(markers.size()>128)output.unsupported_markers+=markers.size()-128;
}

}
