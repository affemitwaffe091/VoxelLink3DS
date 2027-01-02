#include "banner_patterns.hpp"
#include <algorithm>
#include <limits>
namespace mc {
namespace {
bool u8(std::istream& i,std::uint8_t& v){int x=i.get();if(x<0)return false;v=std::uint8_t(x);return true;}
bool u16(std::istream& i,std::uint16_t& v){std::uint8_t a,b;if(!u8(i,a)||!u8(i,b))return false;v=std::uint16_t(a|(unsigned(b)<<8));return true;}
bool u32(std::istream& i,std::uint32_t& v){std::uint16_t a,b;if(!u16(i,a)||!u16(i,b))return false;v=std::uint32_t(a)|(std::uint32_t(b)<<16);return true;}
bool name(std::istream& in,std::string& s,bool resource){
 std::uint8_t n;if(!u8(in,n)||!n||n>128)return false;
 s.resize(n);if(!in.read(s.data(),n))return false;
 unsigned colon=0;for(char c:s){
  if(c==':'){++colon;continue;}
  if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||(resource&&(c=='-'||c=='.'||c=='/'))))return false;
 }
 if(colon!=(resource?1u:0u)||s.front()==':'||s.back()==':')return false;
 if(resource){
  auto k=s.find(':');if(s.substr(0,k).find('/')!=std::string::npos)return false;
  auto path=std::string_view(s).substr(k+1);
  while(true){auto slash=path.find('/');auto part=path.substr(0,slash);if(part.empty()||part=="."||part=="..")return false;if(slash==path.npos)break;path.remove_prefix(slash+1);}
 }
 return true;
}
constexpr std::array<std::string_view,16> dye_names{"white","orange","magenta","light_blue","yellow","lime","pink","gray","light_gray","cyan","purple","blue","brown","green","red","black"};
std::uint8_t mul(unsigned a,unsigned b){return std::uint8_t((a*b+127)/255);}
}
bool BannerDyeTable::load(std::istream& in,std::uint32_t expected){
 char h[4];std::uint32_t protocol;std::uint16_t n;
 if(!expected||!in.read(h,4)||h[0]!='V'||h[1]!='B'||h[2]!='D'||(h[3]!='1'&&h[3]!='2')||!u32(in,protocol)||protocol!=expected||!u16(in,n)||!n||n>1024)return false;
 std::vector<Row> rows(n);
 for(auto& row:rows)if(!u16(in,row.state)||!row.state||!u8(in,row.dye)||row.dye>=dye_names.size()||(h[3]=='2'&&(!u8(in,row.direction)||row.direction>15)))return false;
 for(std::size_t i=1;i<rows.size();++i)if(rows[i-1].state>=rows[i].state)return false;
 if(in.peek()!=EOF||in.bad())return false;
 rows_.swap(rows);return true;
}
const char* BannerDyeTable::dye(std::uint32_t state)const{
 auto it=std::lower_bound(rows_.begin(),rows_.end(),state,[](const Row& row,std::uint32_t id){return row.state<id;});
 return it!=rows_.end()&&it->state==state?dye_names[it->dye].data():nullptr;
}
int BannerDyeTable::facing(uint32_t state)const{
 auto it=std::lower_bound(rows_.begin(),rows_.end(),state,[](const Row& row,uint32_t id){return row.state<id;});
 return it!=rows_.end()&&it->state==state&&it->direction<16?it->direction:-1;
}
bool BannerPatternCatalog::load(std::istream& in,std::uint32_t expected){
 char h[4];std::uint32_t protocol;std::uint16_t count;
 if(!expected||!in.read(h,4)||h[0]!='V'||h[1]!='B'||h[2]!='P'||(h[3]!='1'&&h[3]!='2')||!u32(in,protocol)||protocol!=expected||!u16(in,count)||!count||count>64)return false;
 BannerPatternCatalog next;next.has_back_=h[3]=='2';
 for(unsigned i=0;i<16;++i){
  auto& dye=next.dyes_[i];if(!name(in,dye.id,false)||dye.id!=dye_names[i])return false;
  for(auto& c:dye.rgb)if(!u8(in,c))return false;
 }
 for(unsigned side=0;side<(next.has_back_?2u:1u);++side){auto& b=next.base_[side];if(!in.read(reinterpret_cast<char*>(b.data()),b.size()))return false;for(std::size_t i=3;i<b.size();i+=4)if(b[i]!=255)return false;}
 next.patterns_.resize(count);
 for(auto& p:next.patterns_){
  if(!name(in,p.id,true))return false;
  for(unsigned side=0;side<(next.has_back_?2u:1u);++side)if(!in.read(reinterpret_cast<char*>(p.pixels[side].data()),p.pixels[side].size()))return false;
 }
 std::sort(next.patterns_.begin(),next.patterns_.end(),[](const auto& a,const auto& b){return a.id<b.id;});
 for(std::size_t i=1;i<next.patterns_.size();++i)if(next.patterns_[i-1].id==next.patterns_[i].id)return false;
 if(in.peek()!=EOF||in.bad()||generation_==std::numeric_limits<std::uint64_t>::max())return false;
 next.generation_=generation_+1;*this=std::move(next);return true;
}
BannerComposeStatus BannerPatternCatalog::key(std::string_view dye,const BannerVisual& visual,bool back,std::vector<std::uint8_t>& out)const{
 if(!generation_||visual.patterns.size()>64||(!visual.present&&!visual.patterns.empty()))return BannerComposeStatus::invalid;
 if(back&&!has_back_)return BannerComposeStatus::unknown;
 auto dye_index=[&](std::string_view id)->unsigned{for(unsigned i=0;i<dyes_.size();++i)if(dyes_[i].id==id)return i;return unsigned(dyes_.size());};
 unsigned d=dye_index(dye);if(d>=dyes_.size())return BannerComposeStatus::unknown;
 out.clear();out.reserve(2+visual.patterns.size()*2);out.push_back(back?1:0);out.push_back(std::uint8_t(d));
 for(auto& pattern:visual.patterns){
  auto it=std::lower_bound(patterns_.begin(),patterns_.end(),pattern.pattern,[](const auto& p,const auto& id){return p.id<id;});
  d=dye_index(pattern.color);
  if(it==patterns_.end()||it->id!=pattern.pattern||d>=dyes_.size())return BannerComposeStatus::unknown;
  out.push_back(std::uint8_t(it-patterns_.begin()));out.push_back(std::uint8_t(d));
 }
 return BannerComposeStatus::ok;
}
BannerTile BannerPatternCatalog::compose_key(const std::vector<std::uint8_t>& key)const{
 const auto side=key[0];BannerTile out=base_[side];const auto& dye=dyes_[key[1]].rgb;
 for(std::size_t i=0;i<out.size();i+=4)for(unsigned c=0;c<3;c++)out[i+c]=mul(out[i+c],dye[c]);
 for(std::size_t k=2;k+1<key.size();k+=2){
  const auto& pattern=patterns_[key[k]].pixels[side];const auto& color=dyes_[key[k+1]].rgb;
  for(std::size_t i=0;i<out.size();i+=4){
   unsigned a=pattern[i+3];if(!a)continue;
   for(unsigned c=0;c<3;c++){unsigned src=mul(pattern[i+c],color[c]);out[i+c]=std::uint8_t((src*a+unsigned(out[i+c])*(255-a)+127)/255);}
  }
 }
 return out;
}
BannerComposeStatus BannerPatternCatalog::compose(std::string_view dye,const BannerVisual& v,BannerTile& out)const{
 return compose_side(dye,v,false,out);
}
BannerComposeStatus BannerPatternCatalog::compose_side(std::string_view dye,const BannerVisual& v,bool back,BannerTile& out)const{
 std::vector<std::uint8_t> key;auto stat=this->key(dye,v,back,key);if(stat==BannerComposeStatus::ok)out=compose_key(key);return stat;
}
void BannerTileCache::clear(){entries_.clear();catalog_=nullptr;generation_=0;hits_=misses_=evictions_=0;}
BannerComposeStatus BannerTileCache::resolve(const BannerPatternCatalog& catalog,std::string_view dye,const BannerVisual& v,BannerTile& out){
 return resolve_side(catalog,dye,v,false,out);
}
BannerComposeStatus BannerTileCache::resolve_side(const BannerPatternCatalog& catalog,std::string_view dye,const BannerVisual& v,bool back,BannerTile& out){
 if(catalog_!=&catalog||generation_!=catalog.generation()){clear();catalog_=&catalog;generation_=catalog.generation();}
 std::vector<std::uint8_t> key;auto stat=catalog.key(dye,v,back,key);if(stat!=BannerComposeStatus::ok)return stat;
 auto it=std::find_if(entries_.begin(),entries_.end(),[&](const auto& a){return a.key==key;});
 if(it!=entries_.end()){out=it->tile;++hits_;std::rotate(it,it+1,entries_.end());return BannerComposeStatus::ok;}
 ++misses_;out=catalog.compose_key(key);
 if(entries_.size()==capacity){entries_.erase(entries_.begin());++evictions_;}
 entries_.push_back({std::move(key),out});return BannerComposeStatus::ok;
}
}
