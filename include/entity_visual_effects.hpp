#pragma once
#include "gameplay_wire.hpp"
#include "mesh.hpp"
#include <string_view>
namespace mc {
// Known invisible server entities and dedicated effect types never fall back
// to a misleading diagnostic solid body. Collision authority is unchanged.
bool no_entity_proxy779(std::string_view exact_type) noexcept;
struct ItemProjectileAppearance {ItemStack item;float size=0;bool crossed=true;};
bool item_projectile_appearance779(std::string_view exact_type,const EntitySurvival779*,ItemProjectileAppearance&);
struct PrimedBlockAppearance {BlockState state=0;uint32_t fuse=0;bool fuse_known=false;};
bool primed_block_appearance779(const EntitySurvival779*,PrimedBlockAppearance&) noexcept;
float observed_fangs_progress779(const EntitySurvival779*,uint64_t now) noexcept;
// Bounded procedural visual for an actual loaded lightning-bolt entity;
// not a generated weather event, and never modifies server/world state.
std::vector<MeshVertex> build_lightning_visual779(const EntityState&,Vec3 camera,uint64_t now,size_t limit=192);
}
