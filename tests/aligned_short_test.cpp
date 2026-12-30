#include "indexed_quads.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <algorithm>
using namespace mc;
static float f24(float v){
 if(!v)return v;
 int e=0;float m=std::frexp(v,&e);
 return std::ldexp(std::trunc(std::ldexp(m,17)),-17+e);
}
int main(){
 float uv_error=0,rgba_error=0;
 for(unsigned i=0;i<32768;++i){
  CompactVertex v{std::int16_t(i%257),std::int16_t((i*3)%257),std::int16_t((i*7)%257),uint8_t(i),uint8_t(i/2),uint8_t(i/4),uint8_t(i/8),std::int16_t(i),std::int16_t(32767-i),1};
  AlignedShortVertex a{};assert(aligned_short_vertex(v,a));
  auto f=compact_to_float(v);
  assert(f24(a.x/16.f)==f.x&&f24(a.y/16.f)==f.y&&f24(a.z/16.f)==f.z&&a.pad==0);
  assert(a.r==v.r&&a.g==v.g&&a.b==v.b&&a.a==v.a&&a.u==v.u&&a.v==v.v);
  uv_error=std::max(uv_error,std::abs(f24(a.u*f24(1.f/32767.f))-f24(f.u)));
  uv_error=std::max(uv_error,std::abs(f24(a.v*f24(1.f/32767.f))-f24(f.v)));
  rgba_error=std::max(rgba_error,std::abs(f24(a.r*f24(1.f/255.f))-f24(f.r)));
  rgba_error=std::max(rgba_error,std::abs(f24(a.a*f24(1.f/255.f))-f24(f.a)));
 }
 assert(uv_error<.00002f&&rgba_error<.00002f);
 AlignedShortVertex out{};
 assert(!aligned_short_vertex({17,0,0,0,0,0,0,0,0,0},out));
 assert(!aligned_short_vertex({0,0,0,0,0,0,0,-1,0,0},out));
 assert(!aligned_short_vertex({0,0,0,0,0,0,0,0,0,2},out));
 assert(aligned_short_vertex({16,16,16,255,255,255,255,32767,32767,0},out)&&out.x==256&&out.y==256&&out.z==256);
 printf("PASS aligned16 all 32768 UV values, all 256 RGBA channels, exact fixed position, modeled UV max error %.9f, RGBA %.9f\n",uv_error,rgba_error);
}
