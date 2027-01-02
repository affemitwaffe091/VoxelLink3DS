#include "fixture_state.hpp"
#include <cstdio>
#include <array>
int main(){
 companion::FixtureState state;std::array<uint8_t,8204> p{};
 for(unsigned i=0;i<512&&!state.closed;++i){
  uint8_t h[3];if(std::fread(h,1,3,stdin)!=3)return 1;
  size_t n=size_t(h[1])*256+h[2];
  if(n>p.size()||std::fread(p.data(),1,n,stdin)!=n||!state.apply(h[0],p.data(),n))return 2;
  if(h[0]==2)std::printf("section=%zu value=%u\n",state.sections.size(),state.sections.begin()->second[4095]);
  if(h[0]==5)std::printf("inventory=%u\n",state.inventory[0].count);
  if(h[0]==10&&state.resource_ready)std::printf("resource=%zu\n",state.resource.size());
  if(h[0]==9)std::printf("tick=%u\n",state.tick);
 }
 if(!state.closed)return 3;
 std::puts("native consumer closed");return 0;
}
