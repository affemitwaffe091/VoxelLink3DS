#include "vanilla_mining.hpp"
#include <algorithm>
#include <cstring>
namespace mc {
namespace {uint32_t be32(const uint8_t*p){return (uint32_t(p[0])<<24)|(uint32_t(p[1])<<16)|(uint32_t(p[2])<<8)|p[3];}}
bool VanillaMiningRules::load(const uint8_t*p,size_t size,uint32_t proto,const std::array<uint8_t,32>&digest){
    constexpr size_t header=44,record=8,max_rows=65536;
    if(!p||size<header||std::memcmp(p,"VMI1",4)||!proto||be32(p+4)!=proto||
       std::all_of(digest.begin(),digest.end(),[](uint8_t v){return v==0;})||std::memcmp(p+12,digest.data(),digest.size()))return false;
    size_t n=be32(p+8);if(!n||n>max_rows||size!=header+n*record)return false;
    std::vector<Row> candidate;candidate.reserve(n);
    for(size_t i=0;i<n;++i){auto q=p+header+i*record;Row v{be32(q),be32(q+4)};
        if(v.state>0x7fffffff||!v.ticks||v.ticks>12000||(i&&v.state<=candidate.back().state))return false;
        candidate.push_back(v);
    }rows_.swap(candidate);return true;
}
uint32_t VanillaMiningRules::ticks(uint32_t state)const{
    auto r=std::lower_bound(rows_.begin(),rows_.end(),state,[](const Row&e,uint32_t id){return e.state<id;});
    return r!=rows_.end()&&r->state==state?r->ticks:0;
}
}
