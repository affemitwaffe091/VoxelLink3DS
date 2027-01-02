#pragma once
#include "actor_skins.hpp"
#include "piston_visual_tracker.hpp"
#include "actor_motion.hpp"
#include "block_actor_visuals.hpp"
#include "client_session.hpp"
#include "item_icons.hpp"
#include "item_style_bridge.hpp"
#include "local_visual_types.hpp"
#include <map>
namespace mc {
// CPU-side frame assembly independent of PICA resource lifetime and main
// menu/network scheduling. Only confirmed session state is consumed.
struct ActorPresentationFrame {
 TexturedMesh world;ActorSkinMesh hand;std::vector<int32_t> ids;
 bool local=false,viewmodel_ready=false;unsigned custom=0,leads=0,trim_seen=0,trim_bound=0,pistons=0;std::vector<BlockPos> piston_failures;
};
class ActorPresentationBuilder {
 int8_t visual_use_hand=-1;uint64_t visual_use_started=0;ActorMotion motion_;BlockActorVisuals block_models_;
public:
 void reset(){visual_use_hand=-1;visual_use_started=0;motion_.clear();block_models_.clear();}
 ActorPresentationFrame build(const ClientSession&,const ModRegistry&,const Gameplay&,
    const LocalVisualTypes&,ItemIcons*,ActorSkinCatalog&,const std::map<PlayerUuid779,int>&,
    const PlayerUuid779& local_uuid,bool local_uuid_known,Vec3 origin,Vec3 direction,
    uint64_t now,bool external,bool first_person,bool mining,const ArmorTrimCatalog* trim_catalog=nullptr,const WorldActorArt* art_catalog=nullptr,FullVanillaMaterials* materials=nullptr,MapBackgroundLookup map_background=nullptr,MapDecorationLookup map_decoration=nullptr,const void* map_art_context=nullptr,const ItemStyleCatalog* styles=nullptr,PotionVisualColor779 potion_colors=nullptr,int32_t hidden_camera_entity=-1,const WorldLighting* lighting=nullptr,float daylight=1.f,const std::vector<PistonVisualInstance>* pistons=nullptr);
};
}
