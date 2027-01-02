#include "actor_scale.hpp"
#include <cassert>
#include <iostream>
#include <limits>
int main(){mc::EntitySurvival779 m;double value=0;assert(mc::actor_attribute_scale779(nullptr,value)&&value==1);assert(mc::actor_attribute_scale779(&m,value)&&value==1);auto& a=m.attributes[30];a.id=30;a.base=.0625;assert(mc::actor_attribute_scale779(&m,value)&&value==.0625);a.base=16;assert(mc::actor_attribute_scale779(&m,value)&&value==16);a.base=1;a.modifiers={{"add",1,0},{"base",.5,1},{"total",1,2}};assert(mc::actor_attribute_scale779(&m,value)&&value==6);a.modifiers.push_back({"bad",1,3});assert(!mc::actor_attribute_scale779(&m,value));a.modifiers.clear();a.base=17;assert(!mc::actor_attribute_scale779(&m,value));a.base=std::numeric_limits<double>::quiet_NaN();assert(!mc::actor_attribute_scale779(&m,value));std::cout<<"Actual canonical scale attribute operations, .0625..16 native actor range and invalid refusal PASS\n";}
