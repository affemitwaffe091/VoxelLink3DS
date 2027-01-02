#pragma once
#include "gameplay.hpp"
#include <array>
namespace mc {
struct ActorMotionFrame {float gait=0,ambient=0;bool moving=false;};
// Visual gait tracks actual interpolated displacement, independent from
// physics/network authority. Fixed capacity; stale actors are replaced.
class ActorMotion {
 struct Clock {int32_t id=0;Vec3 pos{};uint64_t at=0;double gait=0;bool used=false;};
 std::array<Clock,Gameplay::max_entities+1> clocks_{};
public:
 void clear(){for(auto& c:clocks_)c={};}
 ActorMotionFrame sample(int32_t id,Vec3 pos,Vec3 observed_velocity,bool velocity_known,uint64_t now);
};
}
