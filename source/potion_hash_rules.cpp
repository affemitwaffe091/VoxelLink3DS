#include "potion_hash_rules.hpp"
#include <algorithm>
#include <cstring>
namespace mc {
namespace {uint32_t be32(const uint8_t*p){return (uint32_t(p[0])<<24)|(uint32_t(p[1])<<16)|(uint32_t(p[2])<<8)|p[3];}}
bool PotionHashRules::load(const uint8_t*p,size_t n,uint32_t protocol,const std::array<uint8_t,32>&digest){
 if(!p||n<44||std::memcmp(p,"VPH1",4)||!protocol||be32(p+4)!=protocol||std::memcmp(p+12,digest.data(),32)||std::all_of(digest.begin(),digest.end(),[](auto v){return v==0;}))return false;
 size_t count=be32(p+8);if(!count||count>4096||n!=44+count*8)return false;
 std::vector<Row> rows;rows.reserve(count);
 for(size_t i=0;i<count;++i){auto q=p+44+i*8;Row v{be32(q),be32(q+4)};if(v.id>INT32_MAX||(i&&v.id<=rows.back().id))return false;rows.push_back(v);}
 rows_.swap(rows);return true;
}
bool PotionHashRules::lookup(uint32_t id,uint32_t&hash)const{auto r=std::lower_bound(rows_.begin(),rows_.end(),id,[](const Row&e,uint32_t v){return e.id<v;});if(r==rows_.end()||r->id!=id)return false;hash=r->hash;return true;}
}
