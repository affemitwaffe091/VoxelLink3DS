#include "craft_rules.hpp"
#include <algorithm>
#include <cstring>
namespace mc {
namespace {
uint32_t be32(const uint8_t*p){return (uint32_t(p[0])<<24)|(uint32_t(p[1])<<16)|(uint32_t(p[2])<<8)|p[3];}
}
bool SingleCraftRules::load(const uint8_t*p,size_t size,uint32_t protocol,const std::array<uint8_t,32>&digest){
    constexpr size_t header=44,record=10,max_rows=4096;
    if(!p||size<header||std::memcmp(p,"VCR1",4)||!protocol||be32(p+4)!=protocol||
       std::all_of(digest.begin(),digest.end(),[](uint8_t v){return v==0;})||
       std::memcmp(p+12,digest.data(),digest.size()))return false;
    size_t n=be32(p+8);
    if(!n||n>max_rows||size!=header+n*record)return false;
    std::vector<Row> candidate;candidate.reserve(n);
    for(size_t i=0;i<n;++i){
        auto r=p+header+i*record;uint32_t in=be32(r),out=be32(r+4);
        uint16_t amount=uint16_t((uint16_t(r[8])<<8)|r[9]);
        if(!in||!out||in>0x7fffffffu||out>0x7fffffffu||!amount||
           (i&&in<=candidate.back().input))return false;
        candidate.push_back({in,out,amount});
    }
    rows_.swap(candidate);return true;
}
bool SingleCraftRules::permits(uint32_t input,uint32_t output,int32_t count)const{
    auto i=std::lower_bound(rows_.begin(),rows_.end(),input,[](const Row&r,uint32_t x){return r.input<x;});
    return i!=rows_.end()&&i->input==input&&i->output==output&&i->amount==count;
}
}
