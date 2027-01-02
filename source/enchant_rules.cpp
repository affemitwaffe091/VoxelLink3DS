#include "enchant_rules.hpp"
#include <algorithm>
#include <cstring>
namespace mc {
namespace {uint32_t be32(const uint8_t*p){return (uint32_t(p[0])<<24)|(uint32_t(p[1])<<16)|(uint32_t(p[2])<<8)|p[3];}}
bool EnchantRules::load(const uint8_t*p,size_t n,uint32_t protocol,const std::array<uint8_t,32>&digest){
 if(!p||n<44||std::memcmp(p,"VET1",4)||!protocol||be32(p+4)!=protocol||std::memcmp(p+12,digest.data(),32)||std::all_of(digest.begin(),digest.end(),[](auto v){return v==0;}))return false;
 size_t count=be32(p+8);if(!count||count>16384||n!=44+count*4)return false;
 std::vector<uint32_t> ids;ids.reserve(count);
 for(size_t i=0;i<count;++i){uint32_t v=be32(p+44+i*4);if(!v||v>INT32_MAX||(i&&v<=ids.back()))return false;ids.push_back(v);}ids_.swap(ids);return true;
}
bool EnchantRules::permits(uint32_t id)const{return std::binary_search(ids_.begin(),ids_.end(),id);}
}
