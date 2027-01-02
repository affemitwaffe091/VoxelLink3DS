#pragma once
#include "actor_skins.hpp"
#include "full_vanilla_materials.hpp"
#include <array>
namespace mc {
struct ActorTransform {
 Vec3 position{},translation{},scale{1,1,1};
 std::array<double,4> left{0,0,0,1},right{0,0,0,1};
 double yaw=0,pitch=0;bool centered=false;
};
// Independently implemented observed model transform. Fails closed for
// nonfinite or excessive scale/translation/rotation; never gameplay physics.
bool transform_actor_mesh(TexturedMesh&,const ActorTransform&,Vec3 camera);
class BlockActorVisuals {
 struct Entry {BlockState state=0;uint64_t used=0;CompactMesh mesh;};
 std::array<Entry,16> entries_{};uint64_t age_=0;const FullVanillaMaterials* source_=nullptr;
public:
 void clear();
 ActorSkinMesh build(BlockState,FullVanillaMaterials&,ActorSkinCatalog&,const ActorTransform&,Vec3 camera,size_t vertex_budget=2048);
};
}
