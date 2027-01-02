#pragma once
#include "piston_visual_tracker.hpp"
#include "client_session.hpp"
#include "full_vanilla_materials.hpp"
#include "local_visual_types.hpp"
namespace mc {
// Actual loaded, matching Vanilla moving-piston block entity records only.
// Nearest bounded actual carried model candidates; unknown record or state
// remains explicitly diagnostic in terrain. Does not mutate World.
std::vector<PistonVisualInstance> collect_moving_piston_visuals779(const BlockEntityStore779::Records&,const ModRegistry&,const LocalVisualTypes&,const World&,const FullVanillaMaterials&,Vec3 eye);
}
