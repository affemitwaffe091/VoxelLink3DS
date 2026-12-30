#include "stack_limits.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace mc;
int main(int argc,char**argv){
    std::vector<uint8_t> b{'V','S','L','1',0,0,3,11,0,0,0,2};
    std::array<uint8_t,32> hash{};hash[0]=42;b.insert(b.end(),hash.begin(),hash.end());
    b.insert(b.end(),{0,0,0,1,0,64,0,0,0,4,0,16});
    StackLimits limits;
    assert(limits.load(b.data(),b.size(),779,hash)&&limits.count()==2);
    assert(limits.limit(1)==64&&limits.limit(4)==16&&limits.limit(3)==0);
    assert(!limits.load(b.data(),b.size()-1,779,hash)&&limits.limit(1)==64);
    assert(!limits.load(b.data(),b.size(),778,hash));
    auto other=hash;other[1]=1;assert(!limits.load(b.data(),b.size(),779,other));
    b[53]=1;assert(!limits.load(b.data(),b.size(),779,hash)); // duplicate ID
    std::puts("PASS exact protocol and source binding, bounds, transactional rejection");
    if(argc==3){
        std::string hex=argv[2];assert(hex.size()==64);
        std::array<uint8_t,32> expected{};
        for(size_t i=0;i<32;++i){auto nibble=[](char c){assert((c>='0'&&c<='9')||(c>='a'&&c<='f'));return c<='9'?c-'0':c-'a'+10;};expected[i]=uint8_t(nibble(hex[2*i])*16+nibble(hex[2*i+1]));}
        std::ifstream f(argv[1],std::ios::binary);assert(f);
        std::vector<uint8_t> real((std::istreambuf_iterator<char>(f)),{});
        assert(limits.load(real.data(),real.size(),779,expected)&&limits.count()==1686&&limits.limit(1)==64);
        std::printf("PASS explicit local 26.4.1 numeric report: %zu limits, stone1=%u\n",limits.count(),limits.limit(1));
    }
}
