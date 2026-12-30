#include "indexed_quads.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace mc;
// Model 16 mantissa fraction bits with truncation, conservative for values
// encountered here; check exact integer extraction, not physical GPU raster.
static float f24(float v){
 if(!v)return v;
 int e=0;float m=std::frexp(v,&e);
 return std::ldexp(std::trunc(std::ldexp(m,17)),-17+e);
}
int main(){
 float max_error=0;
 for(unsigned hi=0;hi<256;++hi)for(unsigned lo=0;lo<256;++lo){
  CompactVertex v{15,8,2,uint8_t(hi),uint8_t(lo),uint8_t(lo),uint8_t(hi),1234,32767,0};
  auto p=pair_color_vertex(v);
  auto a=compact_to_float(v);
  assert(p.x==a.x&&p.y==a.y&&p.z==a.z&&p.u==a.u&&p.v==a.v);
  for(unsigned k=0;k<2;++k){
   float packed=k?p.ba:p.rg;
   unsigned expected_hi=k?lo:hi,expected_lo=k?hi:lo;
   float high=f24(std::floor(f24(f24(packed)*f24(1.f/256.f))));
   float low=f24(f24(packed)-f24(high*256.f));
   assert(high==float(expected_hi)&&low==float(expected_lo));
   max_error=std::max(max_error,std::abs(f24(high*f24(1.f/255.f))-f24(high/255.f)));
   max_error=std::max(max_error,std::abs(f24(low*f24(1.f/255.f))-f24(low/255.f)));
  }
 }
 assert(max_error<0.00002f);
 auto frac=pair_color_vertex({256,8,200,255,255,255,255,32767,0,1});
 assert(frac.x==16.f&&frac.y==.5f&&frac.z==12.5f&&frac.rg==65535.f&&frac.ba==65535.f);
 printf("PASS 65536 RG/BA pairs exact integer reconstruction, max modeled normalization error %.9f; fractional geometry preserved\n",max_error);
}
