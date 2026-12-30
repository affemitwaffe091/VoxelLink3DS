#include "mesh.hpp"
#include "atlas.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
static BlockStyle count_style(BlockState id,void* context){++*static_cast<unsigned*>(context);return placeholder_style(id);}
int main(){
 TextureAtlas a;assert(a.initialize());auto px=diagnostic_tile(42);
 assert(a.insert(42,px.data(),px.size())&&a.insert(3,px.data(),px.size())&&a.insert(17,px.data(),px.size()));
 AtlasRect x,y,z;assert(a.find(42,x)&&a.find(3,y)&&a.find(17,z)&&x.x==1&&y.x==19&&z.x==37);
 assert(!a.find(5,x)&&!a.insert(17,px.data(),px.size()));
 World w;for(unsigned i=0;i<16;++i)assert(w.set_block(i,0,0,i%3+1));
 auto snap=capture_section_mesh(w,{0,0,0});unsigned calls=0;
 auto m=build_snapshot_mesh(snap,98304,count_style,&calls);auto ref=build_snapshot_mesh(snap);
 assert(m.complete&&m.faces==ref.faces&&m.vertices.size()==ref.vertices.size()&&calls==4);
 for(size_t i=0;i<m.vertices.size();++i){auto u=m.vertices[i],v=ref.vertices[i];assert(u.x==v.x&&u.y==v.y&&u.z==v.z&&u.r==v.r&&u.g==v.g&&u.b==v.b&&u.a==v.a);}
 printf("PASS deterministic palette resolver %u calls vs %zu snapshot cells; out-of-order atlas tile insertion exact\n",calls,snap.states.size());
}
