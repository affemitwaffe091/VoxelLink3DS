#pragma once
#include "gameplay.hpp"
namespace mc {
// Original neutral visual proxy, not a Minecraft model, skin or hitbox.
// Caller only supplies humanoid proportions/animation for a verified type or
// neutral benchmark. Unknown server entity types remain one-box fallback.
struct EntityModelInput {
    Vec3 position{};
    float width=.6f,height=1.8f,yaw=0,phase=0;
    uint32_t color=0x44aaccff;
    int32_t id=0;
    bool articulated=false,moving=false;
};
// Visual-only dimensions; names must come from an exact session registry.
// Unknown names intentionally produce a small unobtrusive proxy. The camera
// guard prevents a proxy surrounding the eye from obscuring terrain; it does
// not change authoritative collision, targeting or entity existence.
EntityModelInput entity_proxy(const char* exact_name,const EntityState&);
bool proxy_contains_camera(const EntityModelInput&,Vec3 camera,double margin=.04);
enum class EntityDetail:uint8_t { far,mid,near };
struct EntityPart {
    Vec3 position{};float width=0,height=0;uint32_t color=0;
    int32_t id=0;EntityDetail detail=EntityDetail::far;
};
struct EntityModelStats {size_t near_count=0,mid_count=0,far_count=0,culled=0,invalid=0,budget_dropped=0;};
// Nearest-first deterministic output, fixed bounded stack, no owned heap or
// hidden GPU allocation. Capacity is part count, each maps to one 36-vertex box.
size_t build_entity_parts(const EntityModelInput*,size_t count,Vec3 camera,
                          EntityPart*,size_t capacity,EntityModelStats&,double view_distance=48.);
}
