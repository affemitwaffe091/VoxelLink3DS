#include "smithing_rules.hpp"
#include <algorithm>
#include <cstring>
namespace mc {
namespace {uint32_t be32(const uint8_t*p){return (uint32_t(p[0])<<24)|(uint32_t(p[1])<<16)|(uint32_t(p[2])<<8)|p[3];}}
bool SmithingRules::load(const uint8_t*p,size_t n,uint32_t protocol,const std::array<uint8_t,32>&digest){
 if(!p||n<44||std::memcmp(p,"VSM1",4)||!protocol||be32(p+4)!=protocol||std::memcmp(p+12,digest.data(),32)||std::all_of(digest.begin(),digest.end(),[](auto v){return v==0;}))return false;
 size_t count=be32(p+8);if(!count||count>4096||n!=44+count*16)return false;
 std::vector<std::array<uint32_t,4>> rows;rows.reserve(count);
 for(size_t i=0;i<count;++i){auto q=p+44+i*16;std::array<uint32_t,4> row{};for(size_t j=0;j<4;++j){row[j]=be32(q+j*4);if(!row[j]||row[j]>INT32_MAX)return false;}if(i&&row<=rows.back())return false;rows.push_back(row);}
 rows_.swap(rows);return true;
}
bool SmithingRules::permits_slot(size_t s,uint32_t id)const{if(s>=3)return false;for(auto&r:rows_)if(r[s]==id)return true;return false;}
bool SmithingRules::permits(const std::array<ItemStack,3>& grid,ItemStack result)const{
 if(!result.hashable()||result.count!=1)return false;
 for(size_t i=0;i<grid.size();++i)if(!grid[i].hashable()||grid[i].count<1||(i==1&&grid[i].count!=1)||grid[i].count>65535)return false;
 // Only damage-only or component-free base upgrades are qualified. Template
 // and addition must remain default, avoiding unknown transformation policy.
 if(!grid[0].complete||!grid[2].complete||(!grid[1].complete&&!grid[1].only_damage_patch()))return false;
 std::array<uint32_t,4> key{grid[0].item,grid[1].item,grid[2].item,result.item};return std::binary_search(rows_.begin(),rows_.end(),key);
}
}
