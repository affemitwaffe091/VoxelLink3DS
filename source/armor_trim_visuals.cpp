#include "armor_trim_visuals.hpp"
#include <algorithm>
#include <cstring>
namespace mc {
namespace {
bool name(std::istream& in,std::string& n){char count;if(!in.get(count)||uint8_t(count)==0||uint8_t(count)>32)return false;n.resize(uint8_t(count));if(!in.read(n.data(),n.size()))return false;return std::all_of(n.begin(),n.end(),[](char c){return (c>='a'&&c<='z')||c=='_';});}
std::string_view vanilla(std::string_view v){constexpr std::string_view prefix="minecraft:";return v.substr(0,prefix.size())==prefix?v.substr(prefix.size()):std::string_view{};}
bool allowed(unsigned slot,unsigned role){return slot==5?role==0:slot==4?role>=1&&role<=3:slot==3?role==1||role==4||role==5:slot==2?role==4||role==5:false;}
}
bool ArmorTrimCatalog::load(std::istream& in,uint32_t expected){
 uint8_t h[10]{};if(expected!=779||!in.read(reinterpret_cast<char*>(h),10)||std::memcmp(h,"VTR1",4)||h[4]!=11||h[5]!=3||h[6]||h[7]||!h[8]||h[8]>64||!h[9]||h[9]>32)return false;
 ArmorTrimCatalog next;next.patterns_.resize(h[8]);next.palettes_.resize(h[9]);std::string prior;
 for(auto& p:next.patterns_){if(!name(in,p.name)||p.name<=prior||!in.read(reinterpret_cast<char*>(p.pixels.data()),p.pixels.size())||std::any_of(p.pixels.begin(),p.pixels.end(),[](auto n){return n>8;}))return false;prior=p.name;}
 prior.clear();for(auto& p:next.palettes_){if(!name(in,p.name)||p.name<=prior||!in.read(reinterpret_cast<char*>(p.rgba.data()),p.rgba.size()))return false;for(unsigned i=3;i<32;i+=4)if(p.rgba[i]!=255)return false;prior=p.name;}
 if(in.peek()!=EOF||in.bad())return false;
 *this=std::move(next);return true;
}
bool ArmorTrimCatalog::tile(std::string_view pattern,std::string_view material,std::string_view armor_item,unsigned slot,unsigned role,unsigned face,ModTexturePixels& out)const{
 if(face>5||!allowed(slot,role))return false;
 pattern=vanilla(pattern);material=vanilla(material);armor_item=vanilla(armor_item);if(pattern.empty()||material.empty()||armor_item.empty())return false;
 auto p=std::lower_bound(patterns_.begin(),patterns_.end(),pattern,[](const auto& a,std::string_view n){return a.name<n;});if(p==patterns_.end()||p->name!=pattern)return false;
 std::string palette(material);const auto prefix=material=="gold"?std::string("golden_"):std::string(material)+"_";
 if(armor_item.substr(0,prefix.size())==prefix&&(material=="copper"||material=="diamond"||material=="gold"||material=="iron"||material=="netherite"))palette+="_darker";
 auto v=std::lower_bound(palettes_.begin(),palettes_.end(),palette,[](const auto& a,std::string_view n){return a.name<n;});if(v==palettes_.end()||v->name!=palette)return false;
 struct UV{unsigned u,v,w,h,d;};static constexpr UV uv[]={{0,0,8,8,8},{16,16,8,12,4},{40,16,4,12,4},{40,16,4,12,4},{0,16,4,12,4},{0,16,4,12,4}};
 const auto [u,y,w,h,d]=uv[role];const unsigned rect[6][4]={{u,y+d,u+d,y+d+h},{u+d+w,y+d,u+d+w+d,y+d+h},{u+d+w,y,u+d+w+w,y+d},{u+d,y,u+d+w,y+d},{u+d,y+d,u+d+w,y+d+h},{u+d+w+d,y+d,u+2*d+2*w,y+d+h}};
 const auto* r=rect[face];ModTexturePixels next{};const unsigned sheet=slot==3?2048:0;
 for(unsigned dy=0;dy<16;++dy)for(unsigned dx=0;dx<16;++dx){const auto sx=r[0]+(2*dx+1)*(r[2]-r[0])/32,sy=r[1]+(2*dy+1)*(r[3]-r[1])/32;const auto value=p->pixels[sheet+sy*64+sx];if(value)std::copy_n(v->rgba.data()+(value-1)*4,4,next.data()+(dy*16+dx)*4);}
 out=next;return true;
}
}
