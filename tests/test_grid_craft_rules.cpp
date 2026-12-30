#include "grid_craft_rules.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace mc;
int main(int argc,char**argv){
    std::vector<uint8_t> b{'V','C','P','1',0,0,3,11,0,0,0,2};
    std::array<uint8_t,32> hash{};hash[0]=42;b.insert(b.end(),hash.begin(),hash.end());
    b.insert(b.end(),{0,0,0,1,0,0,0,10,0,0,0,10,0,0,0,10,0,0,0,10,0,0,0,12});
    b.insert(b.end(),{1,0,0,4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,9,0,0,0,10});
    GridCraftRules rules;assert(rules.load(b.data(),b.size(),779,hash)&&rules.count()==2);
    std::array<ItemStack,4> grid{};grid.fill({10,1,true});
    assert(rules.permits(grid,{12,1,true})&&!rules.permits(grid,{12,2,true}));
    grid[2].count=2;assert(!rules.permits(grid,{12,1,true}));
    grid={};grid[1]={9,1,true};assert(rules.permits(grid,{10,4,true}));
    assert(!rules.load(b.data(),b.size()-1,779,hash)&&rules.permits(grid,{10,4,true}));
    assert(!rules.load(b.data(),b.size(),778,hash));b[69]=1;assert(!rules.load(b.data(),b.size(),779,hash));
    std::puts("PASS shaped/shapeless grid matching, bounds and transactional rejection");
    if(argc==3){
        std::string hex=argv[2];assert(hex.size()==64);std::array<uint8_t,32> expected{};
        for(size_t i=0;i<32;++i){auto nibble=[](char c){assert((c>='0'&&c<='9')||(c>='a'&&c<='f'));return c<='9'?c-'0':c-'a'+10;};expected[i]=uint8_t(nibble(hex[2*i])*16+nibble(hex[2*i+1]));}
        std::ifstream f(argv[1],std::ios::binary);assert(f);std::vector<uint8_t> real((std::istreambuf_iterator<char>(f)),{});
        assert(rules.load(real.data(),real.size(),779,expected)&&rules.count()>=2);
        assert(real.size()==44+rules.count()*24);
        auto be32=[](const uint8_t*p){return (uint32_t(p[0])<<24)|(uint32_t(p[1])<<16)|(uint32_t(p[2])<<8)|p[3];};
        for(size_t i=0;i<rules.count();++i){
            const uint8_t* row=real.data()+44+i*24;
            for(unsigned k=0;k<4;++k){const auto id=be32(row+4+k*4);grid[k]={id,id?1:0,true};}
            ItemStack result{be32(row+20),int32_t((uint32_t(row[2])<<8)|row[3]),true};
            assert(rules.permits(grid,result));result.complete=false;assert(!rules.permits(grid,result));
        }
        grid.fill({75,1,true});assert(rules.permits(grid,{417,1,true}));
        grid={};grid[3]={177,1,true};assert(rules.permits(grid,{77,4,true}));
        std::puts("PASS actual local official crafting-table shaped and birch shapeless rules");
    }
}
