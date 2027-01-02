#include "entity_nametag.hpp"
#include <cassert>
#include <cstdio>
#include <cmath>
using namespace mc;
int main(){
 uint8_t fixture[95*8]{};fixture[('A'-32)*8]=0xf0;fixture[('A'-32)*8+1]=0x9f;
 NameGlyphs font{};assert(name_glyphs_from_bitmap(fixture,95,32,font));
 auto name=build_entity_nametag(font,"AA",{1,2,6},{1,2,0});
 assert(name.size()==42);
 for(auto v:name){assert(std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z));assert(v.z>5.9f&&v.z<=6.f);}
 assert(build_entity_nametag(font,"AA",{1,2,60},{1,2,0}).empty());
 assert(build_entity_nametag(font,"AA",{1,2,6},{1,2,0},12).empty());
 puts("Bounded camera billboard nametag; font, distance, vertex budget, invalid-data regression PASS");
}
