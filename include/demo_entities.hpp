#pragma once
#include "gameplay.hpp"
namespace mc {
// Neutral deterministic visual benchmark; not Minecraft mob AI or server simulation.
struct DemoEntity {
    Vec3 position{};float width=.6f,height=1.8f,yaw=0,pose=0;
    uint32_t color=0;
};
constexpr size_t demo_entity_max=96;
size_t sample_demo_entities(uint64_t ms,Vec3 center,DemoEntity* out,size_t count);
}
