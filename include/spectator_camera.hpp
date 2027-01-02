#pragma once
#include "gameplay_wire.hpp"
namespace mc {
// Render-only camera. Actual admitted spectator target and a verified
// loaded player avatar are mandatory; unsupported entity eye heights never
// override the local camera. No player position/input mutation.
struct SpectatorCamera {int32_t entity=-1;Vec3 eye{},direction{};double yaw=0,pitch=0;bool active()const noexcept{return entity>=0;}};
bool observed_spectator_camera779(bool spectator,int32_t target,const EntityState&,const EntitySurvival779*,bool verified_avatar,double verified_eye_height,SpectatorCamera&) noexcept;
}
