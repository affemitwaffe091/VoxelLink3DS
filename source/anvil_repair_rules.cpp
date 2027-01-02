#include "anvil_repair_rules.hpp"
#include <algorithm>
#include <cstring>
namespace mc {
namespace {uint32_t be32(const uint8_t*p){return (uint32_t(p[0])<<24)|(uint32_t(p[1])<<16)|(uint32_t(p[2])<<8)|p[3];}}
bool AnvilRepairRules::load(const uint8_t*p,size_t n,uint32_t protocol,const std::array<uint8_t,32>&digest){
 if(!p||n<44||std::memcmp(p,"VRA1",4)||!protocol||be32(p+4)!=protocol||std::memcmp(p+12,digest.data(),32)||std::all_of(digest.begin(),digest.end(),[](auto v){return v==0;}))return false;
 size_t count=be32(p+8);if(!count||count>16384||n!=44+count*12)return false;
 std::vector<Row> rows;rows.reserve(count);
 for(size_t i=0;i<count;++i){auto q=p+44+i*12;Row v{be32(q),be32(q+4),be32(q+8)};if(!v.base||v.base>INT32_MAX||v.material>INT32_MAX||!v.max||v.max>INT32_MAX/12||(i&&std::pair(v.base,v.material)<=std::pair(rows.back().base,rows.back().material)))return false;rows.push_back(v);}rows_.swap(rows);return true;
}
uint32_t AnvilRepairRules::durability(uint32_t base,uint32_t material)const{auto key=std::pair(base,material);auto r=std::lower_bound(rows_.begin(),rows_.end(),key,[](const Row&e,auto v){return std::pair(e.base,e.material)<v;});return r==rows_.end()||r->base!=base||r->material!=material?0:r->max;}
}
