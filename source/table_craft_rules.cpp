#include "table_craft_rules.hpp"
#include <algorithm>
#include <cstring>
namespace mc {
namespace {
uint32_t be32(const uint8_t*p){return (uint32_t(p[0])<<24)|(uint32_t(p[1])<<16)|(uint32_t(p[2])<<8)|p[3];}
}
bool TableCraftRules::load(const uint8_t*p,size_t size,uint32_t proto,const std::array<uint8_t,32>&digest){
    constexpr size_t header=44,max_rows=4096;
    if(!p||size<header||(std::memcmp(p,"VCT1",4)&&std::memcmp(p,"VCT2",4))||!proto||be32(p+4)!=proto||
       std::all_of(digest.begin(),digest.end(),[](uint8_t v){return v==0;})||
       std::memcmp(p+12,digest.data(),digest.size()))return false;
    const bool with_remainders=std::memcmp(p,"VCT2",4)==0;const size_t record=with_remainders?80:44;
    size_t n=be32(p+8);if(!n||n>max_rows||size!=header+n*record)return false;
    std::vector<Row> candidate;candidate.reserve(n);
    for(size_t i=0;i<n;++i){
        auto r=p+header+i*record;Row v{};
        if(r[0]>1||r[1])return false;
        v.shapeless=r[0]!=0;v.amount=uint16_t((uint16_t(r[2])<<8)|r[3]);v.output=be32(r+40);
        for(unsigned j=0;j<9;++j){v.pattern[j]=be32(r+4+4*j);if(with_remainders){v.remainders[j]=be32(r+44+4*j);if(v.remainders[j]>INT32_MAX||(!v.pattern[j]&&v.remainders[j]))return false;}}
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
bool TableCraftRules::permits(const std::array<ItemStack,9>& grid,ItemStack result)const{std::array<ItemStack,9> remaining{};return project(grid,result,remaining);}
bool TableCraftRules::project(const std::array<ItemStack,9>& grid,ItemStack result,std::array<ItemStack,9>& remaining)const{
    if(!result.complete||!result.item||result.count<=0)return false;
    std::array<uint32_t,9> shaped{};
    for(size_t i=0;i<9;++i){
        auto e=grid[i];if(!e.complete||(e.count<0||e.count>65535)||(e.item==0)!=(e.count==0))return false;
        shaped[i]=e.item;
    }
    auto shapeless=shaped;std::sort(shapeless.begin(),shapeless.end());
    for(const auto& row:rows_)if(row.pattern==(row.shapeless?shapeless:shaped)&&row.output==result.item&&row.amount==result.count){
        std::array<ItemStack,9> projected{};
        if(std::any_of(row.remainders.begin(),row.remainders.end(),[](uint32_t x){return x!=0;})&&std::any_of(grid.begin(),grid.end(),[](const ItemStack& i){return i.count>1;}))return false;
        for(size_t i=0;i<9;++i){size_t index=i;if(row.shapeless){auto it=std::find(row.pattern.begin(),row.pattern.end(),shaped[i]);if(it==row.pattern.end())return false;index=size_t(it-row.pattern.begin());}
            if(row.remainders[index]){if(grid[i].count!=1)return false;projected[i]={row.remainders[index],1,true};}
        }remaining=projected;return true;
    }
    return false;
}
}
