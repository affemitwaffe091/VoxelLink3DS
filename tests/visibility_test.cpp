#include "visibility.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace mc;
int main() {
    ViewCamera c;
    c.vertical_fov=1.57079632679;c.aspect=1;c.far_z=80;
    SectionFrustum f;
    assert(f.initialize(c));
    assert(f.visible({0,0,-1}));
    assert(f.visible({0,0,-2}));
    assert(!f.visible({0,0,1}));
    assert(!f.visible({6,0,-1}));
    assert(!f.visible({0,0,-7}));
    assert(!f.visible({0,6,-1}));
    assert(f.visible({1,0,-2})); // conservative box crossing side
    c.yaw=1.57079632679;
    assert(f.initialize(c));
    assert(f.visible({1,0,0})&&!f.visible({-2,0,0}));
    c.yaw=0;c.pitch=1.3;
    assert(f.initialize(c));
    assert(f.visible({0,1,0})&&!f.visible({0,-3,0}));
    c.pitch=0;c.x=29000000;c.z=-29000000;
    assert(f.initialize(c));
    auto p=section_position(29000000,0,-29000016);
    assert(f.visible(p));
    c.aspect=0;assert(!f.initialize(c)&&f.visible({10000,0,0}));
    c={};
    std::vector<SectionPos> sections={{0,0,-5},{0,0,-1},{0,0,-3}};
    sort_section_positions(sections,c,false);
    assert(sections[0].z==-1&&sections[2].z==-5);
    sort_section_positions(sections,c,true);
    assert(sections[0].z==-5&&sections[2].z==-1);
    puts("PASS section frustum and transparent ordering");
}
