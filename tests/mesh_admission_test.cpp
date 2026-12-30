#include "mesh_admission.hpp"
#include <cassert>
#include <cstdio>
#include <limits>
#include <initializer_list>
using namespace mc;
int main(){
 for(std::size_t cap_mib:{16u,24u,32u,48u}){
  auto cap=cap_mib*1024u*1024u;std::size_t count=0,current=96000;
  constexpr std::size_t tiny=64; // one aligned indexed quad
  while(count<max_resident_mesh_sections){
   assert(mesh_section_admissible(count,false));
   assert(mesh_linear_admissible(tiny,current,cap,cap+mesh_linear_guard-current));
   ++count;current+=tiny;
  }
  assert(count>1024&&!mesh_section_admissible(count,false));
  assert(mesh_section_admissible(count,true));
  assert(!mesh_section_admissible(count+1,true));
  assert(mesh_linear_admissible(cap-current,current,cap,cap-current+mesh_linear_guard));
  assert(!mesh_linear_admissible(cap-current+1,current,cap,cap+mesh_linear_guard));
  assert(!mesh_linear_admissible(tiny,current,cap,mesh_linear_guard+tiny-1));
  assert(!mesh_linear_admissible(tiny,cap+1,cap,std::numeric_limits<std::size_t>::max()));
  assert(!mesh_linear_admissible(std::numeric_limits<std::size_t>::max(),current,cap,std::numeric_limits<std::size_t>::max()));
 }
 puts("PASS all geometry caps, 16384 section map admission and transient byte bounds");
}
