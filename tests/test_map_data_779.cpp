#include "map_data_779.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
    MapUpdate779 u;MapCache779 cache;
    // id42, scale2, unlocked, decorations present 1, type5/-4,+8/r3/no name,
    // 2*2 actual colors at x126,y126.
    Bytes a{42,2,0,1,1,5,252,8,3,0,2,2,126,126,4,12,13,14,15};
    assert(decode_map_update779(a,u,nullptr)&&cache.apply(u));
    auto map=cache.find(42);assert(map&&map->scale==2&&!map->locked&&map->known.count()==4&&map->colors[127*128+127]==15&&map->decorations_known&&map->decorations[0].x==-4);
    Bytes b{42,2,1,0,1,1,127,126,1,99};assert(decode_map_update779(b,u,nullptr)&&cache.apply(u));map=cache.find(42);
    assert(map&&map->locked&&map->known.count()==4&&map->colors[126*128+127]==99&&map->decorations.size()==1);
    auto prior=u;for(size_t n=0;n<a.size();++n){Bytes invalid(a.begin(),a.begin()+n);assert(!decode_map_update779(invalid,u,nullptr)&&u.id==prior.id&&u.colors==prior.colors);}
    auto bad=a;bad[12]=127;assert(!decode_map_update779(bad,u,nullptr));
    Bytes clear{42,2,1,1,0,0};assert(decode_map_update779(clear,u,nullptr)&&cache.apply(u)&&cache.find(42)->decorations.empty());
    for(unsigned i=0;i<8;++i){u.id=100+i;assert(cache.apply(u));}assert(cache.size()==8&&!cache.find(42));cache.clear();assert(!cache.size());
    puts("PASS actual map index rectangles, known mask, decoration updates, transactional validation and bounded retirement");
}
