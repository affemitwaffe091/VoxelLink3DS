#include "indexed_quads.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace mc;
static float f24(float v){
 if(!v)return v;
 int e=0;float m=std::frexp(v,&e);
 return std::ldexp(std::trunc(std::ldexp(m,17)),-17+e);
}
int main(){
 unsigned checked=0;
 for(unsigned x=0;x<=256;++x)for(unsigned y=0;y<=256;++y){
  CompactVertex v{int16_t(x),int16_t(y),256,127,13,99,255,12345,32767,1};
  PairedPositionVertex p{};
  assert(pair_position_vertex(v,p));
  // Mirror actual shader arithmetic in conservative f24 truncation model.
  auto t=f24(p.xy),high=f24(std::floor(f24(t*f24(1.f/256.f))));
  auto low=f24(t-f24(high*256.f));
  float neg=t<0?1.f:0.f,pos=1.f-neg;
  auto newx=f24(f24(high*pos)+f24(f24(-t-1.f)*neg));
  auto newy=f24(f24(low*pos)+f24(256.f*neg));
  assert(newx==x&&newy==y);
  assert(f24(newx/16.f)==float(x)/16.f&&f24(newy/16.f)==float(y)/16.f);
  auto color=pair_color_vertex(v);
  assert(p.z==color.z&&p.rg==color.rg&&p.ba==color.ba&&p.u==color.u&&p.v==color.v);
  if(x%16==0&&y%16==0){v.x/=16;v.y/=16;v.z/=16;v.pad=0;PairedPositionVertex integral{};assert(pair_position_vertex(v,integral)&&integral.xy==p.xy&&integral.z==p.z);}
  ++checked;
 }
 PairedPositionVertex out{};
 assert(!pair_position_vertex({-1,0,0,0,0,0,0,0,0,0},out));
 assert(!pair_position_vertex({17,0,0,0,0,0,0,0,0,0},out));
 assert(!pair_position_vertex({0,0,257,0,0,0,0,0,0,1},out));
 assert(!pair_position_vertex({0,0,0,0,0,0,0,0,0,2},out));
 printf("PASS %u exact fixed-point XY pairs incl 257 upper-bound sentinels, color/UV unchanged and invalid bounds rejected\n",checked);
}
