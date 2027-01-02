#pragma once
#include "textured_mesh.hpp"
#include "gameplay_wire.hpp"
#include "mod_texture.hpp"
#include "armor_trim_visuals.hpp"
#include "world_actor_art.hpp"
#include "map_visuals.hpp"
#include <istream>
namespace mc {
enum class AnimalAppearance:uint8_t {temperate,cold,warm};
enum class ActorRestPose:uint8_t {standing,sitting,lying,crouching,pouncing,rolling,on_back};
enum class HeldUsePose:uint8_t {generic,eat,drink,block,bow,crossbow,spear,scope,brush,horn};
// Bounded painter order for translucent actor faces, in camera-relative space.
bool sort_translucent_actor_faces(std::vector<TexturedVertex>&,Vec3 direction);

struct ActorTrimLayers {uint8_t role_mask=0;std::array<std::array<uint16_t,6>,6> tiles{};};
struct ActorSkinInput {
 const char* exact_name=nullptr; // verified local matching registry only
 Vec3 position{};float yaw=0,head_yaw=0,walk_phase=0;
 bool moving=false,default_adult_scale_verified=false,allow_visual_default=false;
 const EntitySurvival779* survival=nullptr;
 int skin_slot=-1;bool hat=true;
 // Normalized, caller-owned visual state; never alters an entity's authority.
 float head_pitch=0,attack=0,hurt=0,scale_multiplier=1.f,ambient_phase=0,effect_progress=-1.f;
 bool ambient_phase_known=false;
 bool offhand_attack=false,airborne=false,sprinting=false,riding=false;
 int8_t use_hand=-1;HeldUsePose use_pose=HeldUsePose::generic;
 int main_hand_tile=-1,off_hand_tile=-1;
 bool main_hand_block=false,off_hand_block=false;
 AnimalAppearance animal_variant=AnimalAppearance::temperate;
 const char* named_variant=nullptr; // exact registry-constrained internal model name
 ActorRestPose rest_pose=ActorRestPose::standing;
 bool collar_known=false,tamed=false,pumpkin_known=false,pumpkin=true;
 uint8_t collar_dye=0;
 std::array<ActorTrimLayers,8> armor_trims{};
 uint8_t armor_dye_known=0;std::array<uint32_t,8> armor_dye{}; // actual 24-bit RGB when retained

 bool baby_known=false,baby=false,sheep_wool_known=false,sheared=false;
 uint8_t sheep_dye=0,armor_stand_flags=0,joint_mask=0;
 bool armor_stand_flags_known=false;
 std::array<std::array<float,3>,6> joint_pose{};
};
struct ActorItemInput {
 Vec3 position{};float yaw=0,pitch=0,roll=0,bob=0,size=.28f;
 int tile=-1,count=1;bool block=false,projectile=false,crossed=false;
};
struct ActorViewInput {
 int skin_slot=-1,tile=-1,offhand_tile=-1;bool block=false,offhand_block=false,moving=false,map_ready=false,map_two_handed=false;
 int8_t map_hand=-1;
 float phase=0,swing=0,raise=0,use_elapsed=0;
 int8_t use_hand=-1;bool offhand_swing=false;HeldUsePose use_pose=HeldUsePose::generic;
};
struct ActorSkinMesh {TexturedMesh mesh;bool supported=false,pose_approximate=false,hidden=false;std::size_t equipment_drawn=0,equipment_held=0;};
class ActorSkinCatalog {
public:
 static constexpr unsigned skin_slots=6,item_slots=24,trim_slots=216,display_slots=96,map_slots=64,map_cache_slots=2;
 static constexpr size_t actor_vertex_budget=1536,viewmodel_vertex_budget=768;
 // Caller resolves verified icon pixels; an item tile is valid for this frame
 // only. Reuse never changes a tile already referenced by this frame.
 void begin_items(){item_used_.fill(false);trim_used_.fill(false);display_used_.fill(false);}
 bool bind_trim(const ArmorTrimCatalog&,std::string_view pattern,std::string_view material,std::string_view armor_item,uint32_t item,unsigned slot,ActorTrimLayers&);
 int item_tile(uint32_t item,const ModTexturePixels&,bool block_swatch);
 bool load(std::istream&,uint32_t expected_protocol);
 bool attach_world_art(const WorldActorArt&);
 int display_tile(const ModTexturePixels&);
 bool map_cached(uint32_t id,uint64_t revision,uint64_t connection,uint64_t world,unsigned slot=0)const noexcept;
 bool bind_map(uint32_t id,uint64_t revision,uint64_t connection,uint64_t world,const MapVisualPixels&,const MapPresentedPixels* presentation=nullptr,unsigned slot=0);
 ActorSkinMesh framed_map_mesh(const ActorItemInput&,Vec3 camera,size_t max_vertices=384)const;
 ActorSkinMesh painting_mesh(const PaintingArt&,unsigned direction,Vec3 center,Vec3 camera,size_t max_vertices=480)const;
 ActorSkinMesh experience_orb_mesh(unsigned sprite,Vec3 center,Vec3 camera,uint64_t now)const;
 bool install_skin(unsigned slot,const PlayerSkinPixels&,bool slim);
 uint64_t revision()const{return revision_;}
 bool skin_available(unsigned slot)const{return slot<skin_slots&&skin_ready_[slot];}
 const TextureAtlas& atlas()const{return atlas_;}
 std::size_t models()const{return models_.size();}
 std::size_t equipment()const{return gear_.size();}
 ActorSkinMesh build(const ActorSkinInput&,Vec3 camera_origin,size_t max_vertices=actor_vertex_budget)const;
 ActorSkinMesh item_mesh(const ActorItemInput&,Vec3 camera_origin,size_t max_vertices=288)const;
 ActorSkinMesh viewmodel(const ActorViewInput&,size_t max_vertices=viewmodel_vertex_budget)const;
private:
 struct Part {std::array<int8_t,3> lo{},hi{},pivot{};uint8_t group=0,role=0;std::array<uint16_t,6> tiles{};};
 struct Model {std::string name;uint16_t height_mm=0;uint8_t nominal_height=0;std::vector<Part> parts;};
 struct Overlay {uint8_t role=0;std::array<uint16_t,6> tiles{},second{};};
 struct Gear {uint32_t item=0,default_tint=0;uint8_t slot=0,flags=0;std::vector<Overlay> parts;};
 uint16_t skin_base_=0;bool skin_capacity_=false;uint64_t revision_=0;
 uint16_t item_base_=0;bool item_capacity_=false;unsigned item_next_=0;
 std::array<uint32_t,item_slots> item_ids_{};
 std::array<uint32_t,item_slots> item_hashes_{};
 uint16_t art_base_=0,art_count_=0,painting_back_=0,orb_base_=0;
 struct MapBinding {bool valid=false;uint32_t id=0;uint64_t revision=0,connection=0,world=0;};
 uint16_t map_base_=0;unsigned map_capacity_=0;std::array<MapBinding,map_cache_slots> maps_{};
 uint16_t trim_base_=0,trim_capacity_=0;unsigned trim_next_=0;
 uint16_t display_base_=0,display_capacity_=0;unsigned display_next_=0;
 std::array<uint32_t,display_slots> display_hashes_{};std::array<bool,display_slots> display_used_{},display_valid_{};
 std::array<uint32_t,trim_slots> trim_hashes_{};std::array<bool,trim_slots> trim_used_{},trim_valid_{};
 int trim_tile(const ModTexturePixels&);
 std::array<bool,item_slots> item_used_{};
 std::array<bool,skin_slots> skin_ready_{},skin_slim_{},skin_legacy_{};
 TextureAtlas atlas_;std::vector<Model> models_;std::vector<Gear> gear_;std::vector<uint8_t> alpha_;
};
}
