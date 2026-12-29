#include "stream_bench.hpp"
#include <cassert>
#include <cstdio>
int main(){
    mc::World world;mc::StreamBench b;std::vector<mc::SectionPos> changed;
    for(unsigned i=0;i<480;++i){assert(b.advance(world,changed));assert(world.section_count()<=98);}
    assert(!b.advance(world,changed));assert(b.inserted()>200&&b.retired()>100&&b.refused()==0);
    printf("stream synthetic: %u inserted %u retired %zu retained %zu charged bytes\n",b.inserted(),b.retired(),world.section_count(),world.bytes());
}
