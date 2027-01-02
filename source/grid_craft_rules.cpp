#include "grid_craft_rules.hpp"
#include <algorithm>
#include <cstring>
namespace mc {
namespace {
uint32_t be32(const uint8_t*p){return (uint32_t(p[0])<<24)|(uint32_t(p[1])<<16)|(uint32_t(p[2])<<8)|p[3];}
}
bool GridCraftRules::load(const uint8_t*p,size_t size,uint32_t proto,const std::array<uint8_t,32>&digest){
    constexpr size_t header=44,record=24,max_rows=4096;
    if(!p||size<header||std::memcmp(p,"VCP1",4)||!proto||be32(p+4)!=proto||
       std::all_of(digest.begin(),digest.end(),[](uint8_t v){return v==0;})||
       std::memcmp(p+12,digest.data(),digest.size()))return false;
    size_t n=be32(p+8);if(!n||n>max_rows||size!=header+n*record)return false;
    std::vector<Row> candidate;candidate.reserve(n);
    for(size_t i=0;i<n;++i){
        auto r=p+header+i*record;Row v{};
        if(r[0]>1||r[1])return false;
        v.shapeless=r[0]!=0;v.amount=uint16_t((uint16_t(r[2])<<8)|r[3]);v.output=be32(r+20);
        for(unsigned j=0;j<4;++j)v.pattern[j]=be32(r+4+4*j);
        if(!v.amount||!v.output||v.output>0x7fffffffu||
           std::all_of(v.pattern.begin(),v.pattern.end(),[](uint32_t x){return x==0;})||
           std::any_of(v.pattern.begin(),v.pattern.end(),[](uint32_t x){return x>0x7fffffffu;})||
           (v.shapeless&&!std::is_sorted(v.pattern.begin(),v.pattern.end())))return false;
        if(!candidate.empty()){
            const auto& prev=candidate.back();
            if(v.shapeless<prev.shapeless||(v.shapeless==prev.shapeless&&v.pattern<=prev.pattern))return false;
        }
        candidate.push_back(v);
    }
    rows_.swap(candidate);return true;
}
bool GridCraftRules::permits(const std::array<ItemStack,4>& grid,ItemStack result)const{
    if(!result.complete||!result.item||result.count<=0)return false;
    std::array<uint32_t,4> shaped{};
    for(size_t i=0;i<4;++i){
        auto e=grid[i];if(!e.complete||(e.count<0||e.count>65535)||(e.item==0)!=(e.count==0))return false;
        shaped[i]=e.item;
    }
    auto shapeless=shaped;std::sort(shapeless.begin(),shapeless.end());
    for(const auto& row:rows_)if(row.pattern==(row.shapeless?shapeless:shaped)&&row.output==result.item&&row.amount==result.count)return true;
    return false;
}
}
