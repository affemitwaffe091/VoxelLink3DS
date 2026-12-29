#include "demo_entities.hpp"
#include <array>
#include <cassert>
#include <chrono>
#include <cstdio>
using namespace mc;
int main(){
    std::array<DemoEntity,96> a{},b{};
    assert(sample_demo_entities(0,{8,9,8},a.data(),a.size())==96);
    assert(sample_demo_entities(500,{8,9,8},b.data(),b.size())==96);
    assert(a[0].position.z!=b[0].position.z&&a[1].position.x!=b[1].position.x);
    assert(a[0].width!=a[1].width&&a[0].height!=a[1].height);
    assert(sample_demo_entities(4000,{8,9,8},b.data(),b.size())==96&&a[0].position.z==b[0].position.z);
    assert(sample_demo_entities(0,{},nullptr,96)==0);
    assert(sample_demo_entities(0,{},a.data(),100)==96);
    auto start=std::chrono::steady_clock::now();double checksum=0;
    for(unsigned i=0;i<10000;++i){sample_demo_entities(i*16,{8,9,8},a.data(),a.size());checksum+=a[i%96].position.x;}
    double elapsed=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count();
    std::printf("PASS 96 deterministic samples, %.3f us/frame host, checksum %.3f\n",elapsed/10000,checksum);
}
