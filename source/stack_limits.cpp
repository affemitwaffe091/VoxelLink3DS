#include "stack_limits.hpp"
#include <algorithm>
#include <cstring>
namespace mc {
namespace {
uint32_t be32(const uint8_t*p){return (uint32_t(p[0])<<24)|(uint32_t(p[1])<<16)|(uint32_t(p[2])<<8)|p[3];}
}
bool StackLimits::load(const uint8_t* p,size_t size,uint32_t protocol,const std::array<uint8_t,32>& digest){
    constexpr size_t header=44,record=6,max_rows=65536;
    if(!p||size<header||std::memcmp(p,"VSL1",4)||be32(p+4)!=protocol||!protocol||
       std::all_of(digest.begin(),digest.end(),[](uint8_t v){return v==0;})||
       std::memcmp(p+12,digest.data(),digest.size()))return false;
    size_t n=be32(p+8);
    if(!n||n>max_rows||size!=header+n*record)return false;
    std::vector<Row> candidate;candidate.reserve(n);
    for(size_t i=0;i<n;++i){
        auto r=p+header+i*record;uint32_t item=be32(r);
        uint16_t limit=uint16_t((uint16_t(r[4])<<8)|r[5]);
        if(item>0x7fffffffu||!limit||(i&&item<=candidate.back().item))return false;
        candidate.push_back({item,limit});
    }
    rows_.swap(candidate);return true;
}
uint32_t StackLimits::limit(uint32_t item)const{
    auto i=std::lower_bound(rows_.begin(),rows_.end(),item,[](const Row&r,uint32_t x){return r.item<x;});
    return i!=rows_.end()&&i->item==item?i->limit:0;
}
}
