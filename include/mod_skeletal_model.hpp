#pragma once
#include "textured_mesh.hpp"
#include "mod_numeric_animation.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
namespace mc {
// Bounded inert model and numeric animation data. No general Molang, Java, callbacks,
// network state, file access or resource ID inference in these parsers.
constexpr unsigned mod_skeleton_max_bones=128,mod_skeleton_max_cubes=256,mod_skeleton_max_keys=4096;
using SkeletonVec=std::array<float,3>;
struct SkeletonUv {float u=0,v=0,w=0,h=0;bool present=false;uint8_t quarter=0;};
// Face order west,east,down,up,north,south. Raw texture pixel coordinates.
struct SkeletonCube {SkeletonVec origin{},size{},pivot{},rotation{};float inflate=0;bool mirror=false;std::array<SkeletonUv,6> faces{};};
struct SkeletonLocator {std::string name;SkeletonVec position{},rotation{};};
struct SkeletonBone {std::string name;int parent=-1;SkeletonVec pivot{},rotation{};std::vector<SkeletonCube> cubes;std::vector<SkeletonLocator> locators;};
enum class SkeletonDialect:uint8_t {bedrock,geckolib4};
struct ModSkeletalModel {SkeletonDialect dialect=SkeletonDialect::bedrock;std::string identifier;unsigned width=0,height=0;std::vector<SkeletonBone> bones;std::vector<unsigned> order;unsigned cubes=0;};
enum class SkeletonInterpolation:uint8_t {linear,catmullrom,in_sine,out_sine,inout_sine,in_quad,out_quad,inout_quad,in_cubic,out_cubic,inout_cubic,in_quart,out_quart,inout_quart,in_quint,out_quint,inout_quint,in_circ,out_circ,inout_circ};
struct SkeletonKey {double time=0;SkeletonVec pre{},post{};SkeletonInterpolation interpolation=SkeletonInterpolation::linear;std::array<int16_t,3> pre_expr{},post_expr{};};
struct SkeletonChannel {std::vector<SkeletonKey> keys;};
struct SkeletonTrack {unsigned bone=0;SkeletonChannel position,rotation,scale;};
enum class SkeletonLoop:uint8_t {once,loop,hold};
struct ModSkeletalClip {std::string name,model_identifier;SkeletonDialect dialect=SkeletonDialect::bedrock;double duration=0;SkeletonLoop loop=SkeletonLoop::once;bool override_previous=false;std::vector<SkeletonTrack> tracks;std::vector<ModNumericExpression> expressions;};
// Selection is explicit. Unknown geometry/animation, unsupported active
// fields, invalid numeric data, root cycles, and over-budget data fail
// transactionally; existing output remains untouched.
bool parse_mod_skeletal_geometry(const uint8_t*,size_t,std::string_view exact_identifier,ModSkeletalModel&,SkeletonDialect dialect=SkeletonDialect::bedrock);
// Exact module can opt into bounded arithmetic over explicit observed query values;
// default zero rejects all expression strings. Full Molang remains unsupported.
bool parse_mod_skeletal_animation(const uint8_t*,size_t,std::string_view exact_clip,const ModSkeletalModel&,ModSkeletalClip&,uint32_t explicit_numeric_queries=0);
// Row-major affine matrix, transforms model-pixel coordinates. Bone poses
// are evaluated into heap-owned storage, never unbounded native stack.
struct SkeletonMatrix {std::array<float,12> m{1,0,0,0,0,1,0,0,0,0,1,0};};
struct SkeletonPose {std::vector<SkeletonMatrix> bones;};
struct SkeletonAnimationLayer {const ModSkeletalClip* clip=nullptr;double seconds=0;float weight=1;const ModNumericQueries* queries=nullptr;};
bool evaluate_mod_skeleton(const ModSkeletalModel&,const std::vector<SkeletonAnimationLayer>&,SkeletonPose&);
SkeletonVec transform_skeleton_point(const SkeletonMatrix&,SkeletonVec)noexcept;
bool skeleton_attachment(const ModSkeletalModel&,const SkeletonPose&,std::string_view bone,std::string_view locator,SkeletonMatrix&);
// Exact on-demand texture sheet tiled only at actual tile boundaries; no
// resizing. Caller supplies authorized local RGBA and exact geometry dims.
struct ModSkeletalTexture {TextureAtlas atlas;unsigned width=0,height=0,tile=0,columns=0,rows=0;bool transparent=false;std::vector<uint8_t> blended_tiles;};
bool prepare_mod_skeletal_texture(unsigned width,unsigned height,const uint8_t*,size_t,ModSkeletalTexture&);
struct SkeletonMeshInput {double x=0,y=0,z=0;float yaw=0,scale=1,light=1;SkeletonVec view_direction{0,0,1};const SkeletonMatrix* attachment=nullptr;};
// Position is already camera-relative (world renderer performs rebase).
// Geometry uses native 16 model pixels/block, XYZ rotation order. Maximum
// 4096 vertices; fail atomically if expected geometry does not fit.
bool build_mod_skeletal_mesh(const ModSkeletalModel&,const SkeletonPose&,const ModSkeletalTexture&,const SkeletonMeshInput&,size_t max_vertices,TexturedMesh&);
}
