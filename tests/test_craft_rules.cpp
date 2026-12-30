#include "craft_rules.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace mc;
int main(int argc,char**argv){
    std::vector<uint8_t> b{'V','C','R','1',0,0,3,11,0,0,0,2};
    std::array<uint8_t,32> hash{};hash[0]=42;b.insert(b.end(),hash.begin(),hash.end());
    b.insert(b.end(),{0,0,0,9,0,0,0,10,0,4,0,0,0,11,0,0,0,12,0,2});
    SingleCraftRules r;assert(r.load(b.data(),b.size(),779,hash)&&r.count()==2);
    assert(r.permits(9,10,4)&&r.permits(11,12,2)&&!r.permits(9,10,3)&&!r.permits(9,12,4));
    assert(!r.load(b.data(),b.size()-1,779,hash)&&r.permits(9,10,4));
    assert(!r.load(b.data(),b.size(),778,hash));auto other=hash;other[4]=1;
    assert(!r.load(b.data(),b.size(),779,other));b[57]=9;assert(!r.load(b.data(),b.size(),779,hash));
    std::puts("PASS exact recipe table binding, bounds and transactional rejection");
    if(argc==3){
        std::string hex=argv[2];assert(hex.size()==64);
        std::array<uint8_t,32> expected{};
        for(size_t i=0;i<32;++i){auto nibble=[](char c){assert((c>='0'&&c<='9')||(c>='a'&&c<='f'));return c<='9'?c-'0':c-'a'+10;};expected[i]=uint8_t(nibble(hex[2*i])*16+nibble(hex[2*i+1]));}
        std::ifstream f(argv[1],std::ios::binary);assert(f);std::vector<uint8_t> real((std::istreambuf_iterator<char>(f)),{});
        assert(r.load(real.data(),real.size(),779,expected)&&r.count()==3);
        assert(r.permits(175,75,4)&&r.permits(176,76,4)&&r.permits(177,77,4)&&!r.permits(175,77,4));
        std::puts("PASS explicit local oak/spruce/birch numeric recipe rules");
    }
}
