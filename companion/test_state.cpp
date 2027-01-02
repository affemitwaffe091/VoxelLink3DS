#include "fixture_state.hpp"
#include <cassert>
#include <cstdio>
int main(){companion::FixtureState s;uint8_t reset[8]={0,0,0,1};assert(s.apply(1,reset,8));std::array<uint8_t,8204> p{};for(size_t i=0;i<4096;++i)p[13+2*i]=i%31;assert(s.apply(2,p.data(),p.size()));assert(s.sections.begin()->second[4095]==4095%31);
for(size_t i=0;i<p.size();++i){assert(!s.apply(2,p.data(),i));}assert(s.sections.size()==1);
uint8_t item[4]={0,0,1,3};assert(s.apply(5,item,4)&&s.inventory[0].count==3);item[3]=65;assert(!s.apply(5,item,4)&&s.inventory[0].count==3);
uint8_t receipt[12]={0,0,0,1,0,0,0,1};assert(s.apply(9,receipt,12)&&!s.apply(9,receipt,12));assert(!s.apply(1,reset,8));reset[3]=2;assert(s.apply(1,reset,8)&&s.sections.empty()&&!s.inventory[0].count);
for(unsigned i=0;i<256;++i){p[3]=i%128;p[11]=i/128;assert(s.apply(2,p.data(),p.size()));}p[11]=2;assert(!s.apply(2,p.data(),p.size())&&s.sections.size()==256);
assert(s.apply(8,nullptr,0)&&s.sections.empty()&&!s.apply(1,reset,8));puts("bounded native synthetic state PASS");}
