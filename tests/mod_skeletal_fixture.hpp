#pragma once
#include <cmath>
#include <cstdint>
namespace neutral_skeleton_fixture {
constexpr char geo[]=R"({"format_version":"1.12.0","minecraft:geometry":[{"description":{"identifier":"geometry.neutral","texture_width":128,"texture_height":64},"bones":[{"name":"arm","parent":"root","pivot":[0,8,0],"cubes":[{"origin":[0,8,0],"size":[8,8,8],"uv":[60,0]}],"locators":{"held":[8,8,0]}},{"name":"root","pivot":[0,0,0],"cubes":[{"origin":[-4,0,-4],"size":[8,8,8],"uv":{"north":{"uv":[20,16],"uv_size":[-8,8]},"up":{"uv":[0,0],"uv_size":[8,8]}}}]}]}]})";
constexpr char anim[]=R"({"format_version":"1.8.0","animations":{"animation.neutral.hold":{"loop":"hold_on_last_frame","animation_length":2,"bones":{"root":{"position":[2,0,0]},"arm":{"rotation":{"0.0":[0,0,0],"1.0":{"pre":[0,0,90],"post":[0,0,90]},"2.0":[0,0,180]}}}},"animation.neutral.loop":{"loop":true,"animation_length":2,"bones":{"root":{"scale":{"0.0":1,"1.0":{"pre":2,"post":2,"lerp_mode":"catmullrom"},"2.0":1}}}},"animation.neutral.expression":{"bones":{"root":{"rotation":["query.anim_time",0,0]}}}}})";
const uint8_t* b(const char* x){return reinterpret_cast<const uint8_t*>(x);}
bool near(float a,float c){return std::abs(a-c)<.0001f;}
}
