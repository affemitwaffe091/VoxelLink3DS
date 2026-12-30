#include "local_visual_types.hpp"
#include <cassert>
#include <sstream>
#include <cstdio>
using namespace mc;
int main(){
    const char* good="VRS1 779\nminecraft:entity_type 4 neutral:thing\nminecraft:block_entity_type 9 neutral:metadata\nEND\n";
    LocalVisualTypes t;std::istringstream no(good),yes(good);assert(!t.load(no,779,false));assert(t.load(yes,779,true)&&t.count()==2);
    assert(std::string(t.name("minecraft:entity_type",4))=="neutral:thing"&&!t.name("minecraft:block_entity_type",4));
    for(auto x:{"VRS1 778\nEND\n","VRS1 779\nminecraft:entity_type 4 neutral:thing\nminecraft:entity_type 4 neutral:other\nminecraft:block_entity_type 9 neutral:metadata\nEND\n","VRS1 779\nminecraft:entity_type 4 neutral:thing\nminecraft:block_entity_type 9 neutral:metadata\nEND\ntrailing"}){
        std::istringstream bad(x);assert(!t.load(bad,779,true)&&t.count()==2);
    }
    puts("PASS verified bounded local visual names without session authorization");
}
