#include "atlas.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
    TextureAtlas a;
    assert(!a.initialize(129,16));
    assert(!a.initialize(1024,16));
    assert(a.initialize(256,16));assert(a.capacity()==196&&a.pixels().size()==262144);
    auto tile=diagnostic_tile(123);
    assert(tile.size()==1024&&tile==diagnostic_tile(123)&&tile!=diagnostic_tile(124));
    assert(a.insert(1,tile.data(),tile.size()));
    assert(!a.insert(1,tile.data(),tile.size()));
    assert(!a.insert(2,tile.data(),tile.size()-1));
    AtlasRect r;assert(a.find(1,r)&&r.x==1&&r.y==1&&r.size==16);
    assert(r.u0<r.u1&&r.v0<r.v1);
    // Interior and all four edge/corner gutters preserve the nearest texel.
    for(unsigned y=0;y<18;y++)for(unsigned x=0;x<18;x++){
        unsigned sy=y==0?0:y==17?15:y-1;
        unsigned sx=x==0?0:x==17?15:x-1;
        for(unsigned c=0;c<4;c++)
            assert(a.pixels()[(y*256u+x)*4+c]==tile[(sy*16u+sx)*4+c]);
    }
    for(unsigned i=2;i<=196;++i)assert(a.insert(i,tile.data(),tile.size()));
    assert(a.count()==196&&!a.insert(197,tile.data(),tile.size()));
    assert(a.find(196,r)&&r.x==235&&r.y==235);
    puts("PASS bounded original diagnostic atlas with clamped gutters and UV bounds");
}
