#include "world.hpp"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <array>
#include <vector>
int main(){
    using namespace mc;
    using Clock=std::chrono::steady_clock;
    const unsigned counts[]={1,2,3,5,8,16,17,64,256,4096};
    for(auto count:counts){
        std::array<BlockState,SECTION_VOLUME> values{};
        for(size_t i=0;i<values.size();++i)values[i]=uint32_t(((i*509u+17u)%count)*31u+3u);
        Section s;uint64_t crc=0;size_t bytes=0;unsigned bits=0;const auto start=Clock::now();
        for(unsigned j=0;j<150;++j){
            assert(s.assign(values.data()));bytes=s.bytes();bits=s.bits();
            for(size_t i=0;i<values.size();++i){assert(s.at(i)==values[i]);crc=(crc*1099511628211ULL)^s.at(i);}
        }
        const double elapsed=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
        std::printf("states=%u bits=%u bytes=%zu crc=%016llx ms=%.3f\n",count,bits,bytes,(unsigned long long)crc,elapsed);
    }
}
