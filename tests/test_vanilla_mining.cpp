#include "vanilla_mining.hpp"
#include <cassert>
#include <fstream>
#include <iterator>
#include <cstdio>
using namespace mc;
int main(int argc,char**argv){
    std::array<uint8_t,32> hash{};hash[0]=42;
    std::vector<uint8_t> b{'V','M','I','1',0,0,3,11,0,0,0,1};b.insert(b.end(),hash.begin(),hash.end());
    b.insert(b.end(),{0,0,0,10,0,0,0,15});VanillaMiningRules rules;
    assert(rules.load(b.data(),b.size(),779,hash)&&rules.ticks(10)==15&&!rules.ticks(9));
    assert(!rules.load(b.data(),b.size()-1,779,hash)&&rules.ticks(10)==15);
    b.back()=0;assert(!rules.load(b.data(),b.size(),779,hash));
    if(argc==3){std::string h=argv[2];assert(h.size()==64);for(size_t i=0;i<32;++i){auto n=[](char c){assert((c>='0'&&c<='9')||(c>='a'&&c<='f'));return c<='9'?c-'0':c-'a'+10;};hash[i]=uint8_t(n(h[i*2])*16+n(h[i*2+1]));}
        std::ifstream f(argv[1],std::ios::binary);assert(f);std::vector<uint8_t> raw((std::istreambuf_iterator<char>(f)),{});
        assert(rules.load(raw.data(),raw.size(),779,hash)&&rules.count()==4966&&rules.ticks(1)==150&&rules.ticks(10)==15&&rules.ticks(15)==60&&!rules.ticks(88));
    }
    std::puts("PASS exact local known bare-hand ticks, identity bounds and unbreakable fallback");
}
