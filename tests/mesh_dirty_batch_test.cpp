#include "mesh_dirty_batch.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
    MeshDirtyBatch batch;
    for(int y=-4;y<20;++y)assert(batch.section({0,y,0}));
    assert(batch.changed().size()==24&&batch.affected().size()==122&&batch.raw_invalidations()==168);
    std::printf("one full-height column raw=%zu affected=%zu changed=%zu\n",batch.raw_invalidations(),batch.affected().size(),batch.changed().size());
    batch.clear();
    for(int x=0;x<2;++x)for(int z=0;z<2;++z)for(int y=-4;y<20;++y)assert(batch.section({x,y,z}));
    assert(batch.changed().size()==96&&batch.affected().size()==296&&batch.raw_invalidations()==672);
    std::printf("2x2 columns raw=%zu affected=%zu changed=%zu\n",batch.raw_invalidations(),batch.affected().size(),batch.changed().size());
    batch.clear();
    for(int x=-16;x<0;++x)for(int y=-16;y<0;++y)for(int z=-16;z<0;++z)assert(batch.block(x,y,z));
    assert(batch.changed().size()==1&&batch.affected().size()==7&&batch.raw_invalidations()==5632);
    std::printf("4096 block updates raw=%zu affected=%zu changed=%zu\n",batch.raw_invalidations(),batch.affected().size(),batch.changed().size());
    MeshDirtyBatch tiny(7);assert(tiny.section({0,0,0}));assert(!tiny.section({2,0,0}));assert(tiny.changed().size()==1&&tiny.affected().size()==7&&tiny.raw_invalidations()==7);
    tiny.clear();assert(tiny.section({2,0,0}));
    MeshDirtyBatch fluid;
    assert(fluid.set_diagonal(true)&&fluid.section({0,0,0})&&fluid.affected().size()==27&&fluid.affected().count({1,1,1}));
    assert(!fluid.set_diagonal(false));fluid.clear();
    assert(fluid.block(-1,-1,-1)&&fluid.affected().size()==8&&fluid.affected().count({0,0,0}));
    fluid.clear();assert(fluid.block(1,1,1)&&fluid.affected().size()==1);
    fluid.clear();assert(fluid.set_diagonal(false)&&fluid.section({0,0,0})&&fluid.affected().size()==7);
}
