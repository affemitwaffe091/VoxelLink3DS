#include "indexed_quads.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
 AlignedShortVertex vertices[16]{};uint16_t indices[24]{};
 // deliberately mixed order; second/fourth tie exact stable source order.
 for(unsigned q=0;q<4;++q)for(unsigned v=0;v<4;++v){auto& a=vertices[q*4+v];a.z=q==0?256:q==2?0:768;a.x=q*128+v;}
 assert(sort_precise_quad_indices(vertices,4,{0,0,1},indices,24));
 unsigned want[]={1,3,0,2};for(unsigned q=0;q<4;++q){unsigned b=4*want[q];assert(indices[q*6]==b&&indices[q*6+1]==b+1&&indices[q*6+2]==b+2&&indices[q*6+3]==b&&indices[q*6+4]==b+2&&indices[q*6+5]==b+3);}
 assert(sort_precise_quad_indices(vertices,4,{0,0,-1},indices,24)&&indices[0]==8&&indices[6]==0);
 assert(sort_precise_quad_indices(vertices,4,{1,0,0},indices,24)&&indices[0]==12&&indices[18]==0);
 const auto current=indices[0];assert(!sort_precise_quad_indices(vertices,4,{},indices,24)&&indices[0]==current);
 assert(!sort_precise_quad_indices(vertices,4,{0,0,1},indices,18));
 puts("Transparent precise indexed quads: direction, stable ties, original winding, bounded rejection PASS");
}
