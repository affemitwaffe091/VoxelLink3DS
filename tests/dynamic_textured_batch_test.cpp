#include "dynamic_textured_batch.hpp"
#include <cassert>
#include <limits>
#include <cstdio>
using namespace mc;
int main(){
 TexturedMesh m;m.vertices.assign(12,{0,0,1,1,1,1,1,.5f,.5f});m.stats.quads=2;m.stats.opaque_vertices=6;
 assert(validate_dynamic_textured_mesh(m,12)&&!validate_dynamic_textured_mesh(m,11));
 m.stats.opaque_vertices=7;assert(!validate_dynamic_textured_mesh(m,12));m.stats.opaque_vertices=6;
 m.vertices[0].u=1.1f;assert(!validate_dynamic_textured_mesh(m,12));m.vertices[0].u=.5f;
 m.vertices[0].x=std::numeric_limits<float>::quiet_NaN();assert(!validate_dynamic_textured_mesh(m,12));m.vertices[0].x=0;
 m.stats.complete=false;assert(!validate_dynamic_textured_mesh(m,12));m.stats.complete=true;
 assert(!validate_dynamic_textured_mesh(m,8193)&&validate_dynamic_textured_mesh(m,12));
 puts("bounded complete dynamic textured batch validation, malformed/UV/nonfinite/cap refusal PASS");
}
