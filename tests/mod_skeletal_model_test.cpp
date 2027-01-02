#include "mod_skeletal_model.hpp"
#include "dynamic_textured_batch.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
using namespace mc;
#include "mod_skeletal_fixture.hpp"
using namespace neutral_skeleton_fixture;
int main(){
 ModSkeletalModel model;assert(parse_mod_skeletal_geometry(b(geo),strlen(geo),"geometry.neutral",model));assert(model.bones.size()==2&&model.cubes==2&&model.order[0]==1&&model.order[1]==0&&model.bones[0].parent==1);
 ModSkeletalClip hold,loop;assert(parse_mod_skeletal_animation(b(anim),strlen(anim),"animation.neutral.hold",model,hold));assert(parse_mod_skeletal_animation(b(anim),strlen(anim),"animation.neutral.loop",model,loop));assert(hold.tracks.size()==2&&hold.duration==2&&hold.loop==SkeletonLoop::hold);
 assert(!parse_mod_skeletal_animation(b(anim),strlen(anim),"animation.neutral.expression",model,hold)&&hold.name=="animation.neutral.hold");
 ModSkeletalClip expression;const auto query_mask=mod_numeric_query_bit(ModNumericQuery::anim_time);assert(parse_mod_skeletal_animation(b(anim),strlen(anim),"animation.neutral.expression",model,expression,query_mask));assert(expression.expressions.size()==1);SkeletonPose expr_pose;assert(!evaluate_mod_skeleton(model,{{&expression,0,1}},expr_pose));ModNumericQueries query;query.known=query_mask;query.value[0]=90;assert(evaluate_mod_skeleton(model,{{&expression,0,1,&query}},expr_pose));auto expr_point=transform_skeleton_point(expr_pose.bones[1],{0,1,0});assert(near(expr_point[1],0)&&near(expr_point[2],1));
 SkeletonPose p;assert(evaluate_mod_skeleton(model,{{&hold,1,1}},p));SkeletonMatrix attachment;assert(skeleton_attachment(model,p,"arm","held",attachment));auto pos=transform_skeleton_point(attachment,{});assert(near(pos[0],2)&&near(pos[1],16)&&near(pos[2],0));
 assert(evaluate_mod_skeleton(model,{{&hold,3,1}},p));assert(skeleton_attachment(model,p,"arm","held",attachment));pos=transform_skeleton_point(attachment,{});assert(near(pos[0],-6)&&near(pos[1],8));
 assert(evaluate_mod_skeleton(model,{{&loop,3,1}},p));pos=transform_skeleton_point(p.bones[1],{2,3,4});assert(near(pos[0],4)&&near(pos[1],6)&&near(pos[2],8));
 assert(evaluate_mod_skeleton(model,{{&hold,1,.5f},{&loop,3,.5f}},p));assert(skeleton_attachment(model,p,"arm","held",attachment));pos=transform_skeleton_point(attachment,{});assert(near(pos[0],1+1.5f*8/std::sqrt(2.f))&&near(pos[1],1.5f*(8+8/std::sqrt(2.f))));
 assert(!evaluate_mod_skeleton(model,{{&hold,-1,1}},p));
 std::vector<uint8_t> pixels(128*64*4,255);for(unsigned y=0;y<64;y++)for(unsigned x=0;x<128;x++){auto i=(y*128+x)*4;pixels[i]=uint8_t(x);pixels[i+1]=uint8_t(y);if(x>=64)pixels[i+3]=128;}
 ModSkeletalTexture tex;assert(prepare_mod_skeletal_texture(128,64,pixels.data(),pixels.size(),tex));assert(tex.tile==64&&tex.columns==2&&tex.rows==1&&tex.atlas.count()==2&&!tex.blended_tiles[0]&&tex.blended_tiles[1]);
 assert(evaluate_mod_skeleton(model,{{&hold,1,1}},p));TexturedMesh mesh;SkeletonMeshInput input;input.yaw=180;assert(build_mod_skeletal_mesh(model,p,tex,input,4096,mesh));assert(mesh.stats.quads>8&&mesh.stats.opaque_vertices&&mesh.stats.opaque_vertices<mesh.vertices.size()&&validate_dynamic_textured_mesh(mesh,4096));const auto vertex_count=mesh.vertices.size();assert(!build_mod_skeletal_mesh(model,p,tex,input,6,mesh)&&mesh.vertices.size()==vertex_count);
 std::string bad=geo;auto off=bad.find("\"name\":\"root\"");bad.insert(off,"\"parent\":\"arm\",");assert(!parse_mod_skeletal_geometry(b(bad.c_str()),bad.size(),"geometry.neutral",model)&&model.bones.size()==2);
 assert(!parse_mod_skeletal_geometry(b(geo),strlen(geo),"geometry.absent",model));assert(!prepare_mod_skeletal_texture(257,64,pixels.data(),pixels.size(),tex)&&tex.width==128);
 // The exact GeckoLib 4 source (1.21.1) accepts vector/easing objects
 // and maps source X coordinates and X/Y rotation signs explicitly.
 const char* gecko=R"({"format_version":"1.12.0","minecraft:geometry":[{"description":{"identifier":"geometry.gecko","texture_width":64.0,"texture_height":64},"bones":[{"name":"root","pivot":[3,0,0],"cubes":[{"origin":[1,0,0],"size":[8,8,8],"uv":{"north":{"uv":[0,0],"uv_size":[8,8],"uv_rotation":90}}}]}]}]})";
 const char* easing=R"({"animations":{"animation.gecko":{"loop":"hold_on_last_frame","animation_length":1,"bones":{"root":{"position":{"0":{"vector":[0,0,0]},"1":{"vector":[8,0,0],"easing":"easeInQuad","easingArgs":[]}},"rotation":{"vector":[20,30,40]}}}}}})";
 ModSkeletalModel g;assert(parse_mod_skeletal_geometry(b(gecko),strlen(gecko),"geometry.gecko",g,SkeletonDialect::geckolib4));assert(g.bones[0].pivot[0]==-3&&g.bones[0].cubes[0].origin[0]==-9&&g.bones[0].cubes[0].faces[4].quarter==1);
 ModSkeletalClip gc;assert(parse_mod_skeletal_animation(b(easing),strlen(easing),"animation.gecko",g,gc));assert(gc.tracks[0].rotation.keys[0].post==SkeletonVec({-20,-30,40}));assert(evaluate_mod_skeleton(g,{{&gc,.5,1}},p));pos=transform_skeleton_point(p.bones[0],g.bones[0].pivot);assert(near(pos[0],-1)&&near(pos[1],0));assert(!evaluate_mod_skeleton(model,{{&gc,.5,1}},p));
 puts("Native numeric Bedrock/Gecko-style skeletal geometry: hierarchy/transform/locators, layered loop/hold/pre-post animation, exact sheet tile UV split, alpha partition, budgets and unsupported Molang refusal PASS");
}
