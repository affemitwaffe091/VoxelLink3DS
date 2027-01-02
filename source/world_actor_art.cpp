#include "world_actor_art.hpp"
#include <algorithm>
#include <cstring>
namespace mc {
namespace {bool byte(std::istream& i,uint8_t& v){int x=i.get();if(x<0)return false;v=uint8_t(x);return true;}bool word(std::istream& i,uint16_t& v){uint8_t a,b;if(!byte(i,a)||!byte(i,b))return false;v=uint16_t(a|(unsigned(b)<<8));return true;}}
bool WorldActorArt::load(std::istream& in,uint32_t expected){
 char h[4];uint8_t low,high,b,c,rows;uint16_t count;
 if(expected!=779||!in.read(h,4)||std::memcmp(h,"VPA1",4)||!byte(in,low)||low!=11||!byte(in,high)||high!=3||!byte(in,b)||b||!byte(in,c)||c||!byte(in,rows)||!rows||rows>64||!word(in,count)||count<18||count>512)return false;
 WorldActorArt next;next.paintings_.resize(rows);std::string prior;unsigned total=0;
 for(auto& row:next.paintings_){uint8_t n;if(!byte(in,n)||!n||n>32)return false;std::string name(n,' ');if(!in.read(name.data(),n)||name<=prior||!std::all_of(name.begin(),name.end(),[](char x){return (x>='a'&&x<='z')||(x>='0'&&x<='9')||x=='_';}))return false;
  if(!byte(in,row.width)||!byte(in,row.height)||!row.width||!row.height||row.width>4||row.height>4||!word(in,row.first)||row.first!=total)return false;
  total+=unsigned(row.width)*row.height;if(total>count-17u)return false;prior=name;row.name="minecraft:"+name;
 }
 if(total+17!=count)return false;
 next.back_=uint16_t(total);next.orb_=uint16_t(total+1);next.tiles_.resize(count);
 for(auto& tile:next.tiles_)if(!in.read(reinterpret_cast<char*>(tile.data()),tile.size()))return false;
 if(in.peek()!=EOF||in.bad())return false;
 *this=std::move(next);return true;
}
const PaintingArt* WorldActorArt::painting(std::string_view exact)const{
 auto it=std::lower_bound(paintings_.begin(),paintings_.end(),exact,[](const auto& a,std::string_view b){return a.name<b;});return it!=paintings_.end()&&it->name==exact?&*it:nullptr;
}
}
