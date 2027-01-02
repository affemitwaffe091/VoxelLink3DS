#pragma once
#include "actor_skins.hpp"
#include "block_actor_visuals.hpp"
#include "mods.hpp"
namespace mc {
// Exact 779 metadata indices interpreted ONLY after entity type identity is
// established by the current world registry. Visual effects never hitboxes.
bool apply_actor_metadata(ActorSkinInput&,const EntitySurvival779*,const ModRegistry&);
HeldUsePose held_use_pose779(const ItemStack&);
// Older compatible wire adapters may not retain this component yet. Never
// fabricate an observed RGB field from an unknown patch.
template<class Stack> auto observed_item_dye(const Stack& item,uint32_t& rgb,int)
 -> decltype((void)item.dyed_color_present,(void)item.dyed_color,bool()){
 if(!item.dyed_color_present||item.dyed_color>0xffffffu)return false;
 rgb=item.dyed_color;return true;
}
template<class Stack> bool observed_item_dye(const Stack&,uint32_t&,long){return false;}

int8_t observed_living_use_hand779(const EntitySurvival779*); // caller type-binds living entity

struct ItemFrameAppearance {Vec3 normal{};float yaw=0,pitch=0,roll=0;bool item_known=false;ItemStack item{};};
bool item_frame_appearance(std::string_view type,const EntitySurvival779*,ItemFrameAppearance&);
bool item_frame_center779(Vec3 attached_block,Vec3 normal,Vec3& center) noexcept;
struct PaintingAppearance {uint32_t variant=0,direction=0;};
bool painting_appearance779(const EntitySurvival779*,PaintingAppearance&);
bool painting_center779(Vec3 attached_block,unsigned direction,unsigned width,unsigned height,Vec3& center) noexcept;
unsigned experience_orb_sprite779(const EntitySurvival779*) noexcept;
bool falling_block_state779(const EntitySurvival779*,BlockState&);
bool display_transform779(const EntitySurvival779*,const EntityState&,Vec3 camera,ActorTransform&);
bool observed_display_brightness779(const EntitySurvival779*,TexturedMesh&);
}
