#include "bench_worlds.hpp"
#include <cassert>
#include <cstdio>
int main(){for(unsigned i=0;i<6;++i){auto kind=mc::BenchWorld(i);mc::World w(12u*1024u*1024u,8192);std::array<mc::BlockState,4096>a{},b{};unsigned solid=0;for(auto p:mc::bench_positions(6)){mc::generate_bench_section(kind,p,a);mc::generate_bench_section(kind,p,b);assert(a==b&&w.put_section(p,a.data()));for(auto id:a){assert(id<=9);solid+=id!=0;}}assert(w.section_count()==676&&solid>0);printf("%s sections=%zu world=%zu solid=%u\n",mc::bench_world_name(kind),w.section_count(),w.bytes(),solid);}assert(mc::bench_positions(8).size()==1156);}
