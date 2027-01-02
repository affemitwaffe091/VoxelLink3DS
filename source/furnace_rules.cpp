#include "furnace_rules.hpp"
#include <algorithm>
#include <cstring>
namespace mc {
namespace {uint32_t be32(const uint8_t*p){return (uint32_t(p[0])<<24)|(uint32_t(p[1])<<16)|(uint32_t(p[2])<<8)|p[3];}bool type_ok(uint32_t t){return t==11||t==12||t==15||t==23;}}
bool FurnaceRules::load(const uint8_t*p,size_t n,uint32_t protocol,const std::array<uint8_t,32>&digest){
 if(!p||n<44||std::memcmp(p,"VFM1",4)||!protocol||be32(p+4)!=protocol||std::memcmp(p+12,digest.data(),32)||std::all_of(digest.begin(),digest.end(),[](auto v){return v==0;}))return false;
 size_t count=be32(p+8);if(!count||count>16384||n!=44+count*8)return false;
 std::vector<uint64_t> rows;rows.reserve(count);
 for(size_t i=0;i<count;++i){auto q=p+44+i*8;uint32_t t=q[0],slot=q[1],id=be32(q+4);uint64_t key=(uint64_t(t)<<40)|(uint64_t(slot)<<32)|id;
  if(!type_ok(t)||(t==12?slot!=4:slot>1)||q[2]||q[3]||!id||id>INT32_MAX||(i&&key<=rows.back()))return false;
  rows.push_back(key);
 }rows_.swap(rows);return true;
}
bool FurnaceRules::permits(uint32_t t,size_t s,uint32_t id)const{return type_ok(t)&&(t==12?s==4:s<=1)&&std::binary_search(rows_.begin(),rows_.end(),(uint64_t(t)<<40)|(uint64_t(s)<<32)|id);}
}
