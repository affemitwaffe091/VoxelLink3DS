#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <map>
#include <memory>
#include "book_content.hpp"
#include <vector>

namespace mc {
struct Vec3 { double x=0, y=0, z=0; };
struct BlockPos { int32_t x=0,y=0,z=0; };
struct LodestoneTarget {
    bool target_known=false,tracked=true;
    std::string dimension;BlockPos pos{};
    bool bounded() const;
    bool operator==(const LodestoneTarget& v)const{return target_known==v.target_known&&tracked==v.tracked&&dimension==v.dimension&&pos.x==v.pos.x&&pos.y==v.pos.y&&pos.z==v.pos.z;}
};
enum class Face : uint8_t { down=0, up=1, north=2, south=3, west=4, east=5 };
struct Box { double min_x=0,min_y=0,min_z=0,max_x=1,max_y=1,max_z=1; };
struct BlockCell {
    uint32_t state=0; bool loaded=false, solid=false, selectable=false;
    // Water only when verified by the state registry; 0 means dry/unknown.
    float water_height=0, slipperiness=.6f;
    bool climbable=false;
    bool fluid_metadata_known=true; // reviewed classification, not a loaded-state guess
    float lava_height=0,motion_factor=1,jump_factor=1,stuck_xz=1,stuck_y=1;
    int8_t bubble=0;bool bounce=false;
    uint8_t dynamic_collision=0; // 1 scaffolding, 2 powder snow (exact version)
    bool scaffold_bottom_support=false;
    uint8_t shape_overhang=0; // verified signed/out-of-cell shape direction bits (-X,+X,-Y,+Y,-Z,+Z)
};
struct WorldQuery {
    void* context=nullptr;
    BlockCell (*block)(void*,int32_t,int32_t,int32_t)=nullptr;
    // Return number of local collision boxes written (0..capacity); missing callback => cube for solid.
    size_t (*shapes)(void*,uint32_t,Box*,size_t capacity)=nullptr;
    // Optional distinct selection outline; otherwise use collision boxes or a cube.
    size_t (*selection)(void*,uint32_t,Box*,size_t capacity)=nullptr;
    // Filled only in local player simulation; generic queries stay conservative.
    bool local_collision_context=false,descending=false,powder_boots_known=false,powder_boots=false;
    double fall_distance=0;
};
struct PlayerState {
    Vec3 position{}, velocity{};
    float yaw=0, pitch=0;  // Minecraft degrees: yaw=0 faces +Z; pitch>0 looks down.
    bool on_ground=false, horizontal_collision=false, crouching=false, in_water=false, climbing=false;
    bool fluid_contact_known=false,in_lava=false,swimming=false,flying=false,riding=false;
    bool eye_fluid_known=false,eye_in_water=false;double fall_distance=0;bool gliding=false;
};
// Observed values for the existing bounded movement approximation. Missing
// values retain the neutral model; not a claim of exact server physics.
struct MovementTuning {
    double gravity=.08,jump=.42,speed=.1,sneak=.3,step=.6;uint8_t known=0;
    bool abilities_known=false,flying=false,may_fly=false,creative=false,spectator=false;
    double fly_speed=.05;
    bool slow_falling=false,blindness=false;uint8_t levitation_level=0,jump_boost_level=0;
    // Observed bounded exact-version attributes. Defaults retain survival reach.
    double block_reach=4.5,entity_reach=3;bool reach_known=false;
    double attack_speed=4;bool attack_speed_known=false;
    bool mining_known=false;double block_break_speed=1,mining_efficiency=0,submerged_mining_speed=.2;
    uint8_t haste_level=0,mining_fatigue_level=0;
    bool gliding_known=false,gliding=false;
    bool using_item_known=false,using_item=false;int8_t active_use_hand=-1;
    bool scale_known=false,movement_efficiency_known=false,water_movement_efficiency_known=false,dolphins_grace=false;
    bool sleeping_known=false,sleeping=false;
    double scale=1,movement_efficiency=0,water_movement_efficiency=0;
};
struct Input {
    float forward=0, strafe=0;  // forward >0; strafe >0 moves right
    float yaw_delta=0, pitch_delta=0;  // accumulated degrees for this update
    bool jump=false, sprint=false, sneak=false;
};
struct BlockHit { bool hit=false; BlockPos block{}; Face face=Face::up; Vec3 point{}; uint32_t state=0; bool inside=false; };
struct OutlineEdge {Vec3 from{},to{};};
// Selection-outline edges from verified local shape; caller owns rendering.
// A changed/unloaded block returns zero rather than displaying a stale aim.
size_t block_outline(const WorldQuery&,const BlockHit&,OutlineEdge*,size_t capacity);
struct EnchantValue {uint32_t id=0,level=0;bool operator==(const EnchantValue& v)const{return id==v.id&&level==v.level;}};
struct BannerLayerValue {uint32_t pattern=0;uint8_t dye=0;bool operator==(const BannerLayerValue&v)const{return pattern==v.pattern&&dye==v.dye;}};
struct ItemStack {
    uint32_t item=0; int32_t count=0;
    bool complete=true; // component-free exact hash projection only
    // Observed bounded patch values (not inferred defaults). Flags: 1 max stack,
    // 2 max damage, 4 damage, 8 unbreakable. Removed known fields separate.
    uint8_t component_flags=0,removed_flags=0;
    bool unknown_removed=false;
    uint8_t extra_component_flags=0,extra_removed_flags=0,custom_name_length=0;
    std::array<char,150> custom_name{};uint32_t repair_cost=0;
    bool enchant_present=false,stored_enchant_present=false,enchant_hash_known=false,stored_enchant_hash_known=false;
    std::vector<EnchantValue> enchantments{},stored_enchantments{};uint32_t enchant_hash=0,stored_enchant_hash=0;
    bool potion_present=false,potion_hash_known=false,potion_base_present=true,potion_color_present=false,potion_simple=true;uint32_t potion_id=0,potion_hash=0,potion_color=0;
    bool use_effects_present=false,use_effects_removed=false,use_effects_hash_known=false,use_effects_can_sprint=false,use_effects_vibrations=true;float use_effects_speed=.2f;uint32_t use_effects_hash=0;
    bool use_cooldown_present=false,use_cooldown_hash_known=false;float use_cooldown_seconds=0;std::string use_cooldown_group{};uint32_t use_cooldown_hash=0;
    std::shared_ptr<const LodestoneTarget> lodestone{};uint32_t lodestone_hash=0;bool lodestone_hash_known=false;
    bool map_present=false,map_post_present=false,base_color_present=false;uint32_t map_id=0;uint8_t map_post=0,base_color=0;
    bool dyed_color_present=false;uint32_t dyed_color=0;
    std::shared_ptr<const BookContent> book{};bool book_hash_known=false,book_default_content=false;uint32_t book_hash=0;
    bool trim_present=false,trim_hash_known=false;uint32_t trim_material=0,trim_pattern=0,trim_hash=0;
    bool banner_present=false,banner_hash_known=false;uint32_t banner_hash=0;std::vector<BannerLayerValue> banner_layers{};
    bool valid_banner_patch()const{if(!banner_present)return banner_layers.empty();if(!banner_hash_known||banner_layers.size()>16)return false;for(auto& x:banner_layers)if(x.pattern>0x7fffffffu||x.dye>15)return false;return true;}
    bool book_patch()const{return book&&!book_default_content;}
    bool valid_book_patch()const{
        if(!book)return !book_default_content&&!book_hash_known;
        if(!book_hash_known||!book->bounded())return false;
        if(!book_default_content)return true;
        return item==1396&&count>0&&book_hash==0xc574b4c8u&&!book->written&&!book->truncated&&book->editable&&book->title.empty()&&book->author.empty()&&book->pages.empty();
    }
    bool hashable()const{return custom_name_length<=custom_name.size()&&(!custom_name_length||(extra_component_flags&1))&&valid_book_patch()&&(!potion_color_present||potion_present)&&(!use_effects_present||(use_effects_hash_known&&!use_effects_removed&&use_effects_speed>=0&&use_effects_speed<=1))&&(!use_cooldown_present||use_cooldown_hash_known)&&(!lodestone||(lodestone_hash_known&&lodestone->bounded()))&&!map_post_present&&(!trim_present||(trim_hash_known&&trim_material<=0x7fffffffu&&trim_pattern<=0x7fffffffu))&&valid_banner_patch()&&(!dyed_color_present||dyed_color<=0xffffffu)&&(!base_color_present||base_color<=15)&&(!map_present||map_id<=0x7fffffffu)&&(complete?(!component_flags&&!removed_flags&&!unknown_removed&&!potion_present&&!use_effects_present&&!use_effects_removed&&!use_cooldown_present&&!lodestone&&!extra_component_flags&&!extra_removed_flags&&!enchant_present&&!stored_enchant_present&&!map_present&&!base_color_present&&!dyed_color_present&&!banner_present&&!trim_present&&!book_patch()):(((component_flags|removed_flags|extra_component_flags|extra_removed_flags)!=0||potion_present||use_effects_present||use_effects_removed||use_cooldown_present||lodestone||enchant_present||stored_enchant_present||map_present||base_color_present||dyed_color_present||banner_present||trim_present||book_patch())&&(!potion_present||(potion_simple&&potion_hash_known))&&(!enchant_present||enchant_hash_known)&&(!stored_enchant_present||stored_enchant_hash_known)&&!unknown_removed&&!(component_flags&removed_flags)&&!((component_flags|removed_flags)&0xf0)&&!(extra_component_flags&extra_removed_flags)&&!((extra_component_flags|extra_removed_flags)&~3u)));}
    bool only_damage_patch()const{return !book&&!complete&&component_flags==4&&!removed_flags&&!unknown_removed&&!potion_present&&!use_effects_present&&!use_effects_removed&&!use_cooldown_present&&!lodestone&&!extra_component_flags&&!extra_removed_flags&&!enchant_present&&!stored_enchant_present&&!map_present&&!map_post_present&&!base_color_present&&!dyed_color_present&&!banner_present&&!trim_present;}
    uint32_t max_stack_size=0,max_damage=0,damage=0;
};
// For destructive UI review: only completely hashable, exactly observed
// stacks can prove unchanged identity. Unknown or partially retained patches
// fail closed, even if the visible item and count happen to match.
bool observed_stack_equal(const ItemStack&,const ItemStack&);
// Exact vanilla 779 item IDs with no held-use duration.
inline bool instant_selector_item(uint32_t id){return id==1175||id==1176||id==1211||id==1416;}
// Local version-data guide only: no server recipe unlock, autofill or
// fabricated inventory output. Each ingredient exposes exact alternatives.
// Server-unlocked recipe display data, distinct from the local manual guide.
// A preview can be explicitly approximate (generated dye/trim/potion result).
struct ServerRecipeIcon {uint32_t item=0;int32_t count=0;bool complete=true;};
struct ServerRecipeSlot {ServerRecipeIcon icon{};std::vector<uint32_t> alternatives{};std::vector<std::string> tags{};bool approximate=false;};
struct ServerRecipeEntry {uint32_t id=0;uint8_t type=0,width=0,height=0,category=0,flags=0;int32_t group=-1;std::vector<ServerRecipeSlot> ingredients{};ServerRecipeSlot result{};uint32_t station=0;};
struct RecipeGuideIngredient {uint32_t item=0;uint16_t alternatives=0;};
struct RecipeGuideEntry {ItemStack result{};uint8_t width=0,height=0;std::array<RecipeGuideIngredient,9> ingredients{};};
using RecipeGuideCountQuery=size_t(*)(void*,bool table);
using RecipeGuideEntryQuery=bool(*)(void*,size_t,bool table,RecipeGuideEntry&);
using RecipeGuideChoiceQuery=bool(*)(void*,size_t,bool table,size_t ingredient,size_t alternative,uint32_t&);
struct MerchantOffer {
    ItemStack base_a{},cost_b{},result{};
    int32_t uses=0,max_uses=0,xp=0,special_price=0,demand=0;
    float price_multiplier=0;bool out_of_stock=false;
};
struct MerchantOfferView {MerchantOffer offer{};uint32_t adjusted_a=0;bool available=false;};
struct MerchantStatus {int32_t level=0,xp=0;bool show_progress=false,can_restock=false;};
struct StonecutRecipe {std::vector<uint32_t> input_ids;std::string input_tag;ItemStack result;};
struct RecipePropertyItems {std::string name;std::vector<uint32_t> ids;};
using RecipeTagQuery=int(*)(void*,const std::string&,uint32_t); // -1 unknown, 0 absent, 1 member
struct PickupNotice {int32_t item_entity=0,player_entity=0,amount=0;bool known=false;};
struct EntityState {
    int32_t id=0; uint32_t type=0; Vec3 position{}; float yaw=0,pitch=0;
    // Render-only interpolation; authoritative position above remains unchanged.
    Vec3 visual_position{};
    float visual_yaw=0,visual_pitch=0;
    double visual_remaining=0;
    float head_yaw=0;bool on_ground=false;
    Vec3 velocity{};bool velocity_known=false;
    std::array<uint8_t,16> uuid{};
};
struct EntityPathStep {Vec3 position{};uint32_t tick_offset=0;};
enum class EventKind : uint8_t {
    movement, teleport_confirm, select_slot, dig_start, dig_cancel, dig_finish, use_block,
    swing, attack_entity, chat, click_slot, close_container, punch, drop_selected, respawn, use_item, release_item, interact_entity, menu_button, anvil_rename, select_trade, creative_set_slot, flight_mode, beacon_effect, vehicle_move, place_recipe, glide_start, edit_book, wake, mount_jump, mount_inventory
};
struct CraftTableProjection {std::array<ItemStack,9> grid{},remainders{};};
struct GameplayEvent {
    EventKind kind=EventKind::movement;
    PlayerState player{};
    Input input{};  // normalized local intent for protocol player-input packets
    BlockHit hit{};
    Vec3 entity_offset{};
    int32_t value=0, sequence=0, container=0, state=0, slot=0, button=0, mode=0;
    ItemStack slot_item{}, carried{}; // pre-click authoritative stacks
    std::vector<uint16_t> drag_slots{};
    std::vector<std::string> book_pages{};
    std::vector<ItemStack> transfer_before{}; // explicit multi-slot generic click snapshot
    bool player_transfer_verified=false;
    bool server_directed_click=false; // explicit no local slot predictions
    bool server_directed_result_take=false; // actual known output, ordinary left-click, empty cursor
    bool server_directed_cursor_hint=false; // ordinary restricted pickup/deposit, actual pre-click identity only
    bool mount_menu=false,mount_gear_verified=false;uint8_t mount_columns=0,mount_kind=0;int32_t mount_entity=-1;
    // Exact mapped menu constraints supplied only by verified session rules.
    bool shulker_menu=false,storage_insert_verified=false;
    bool equipment_slot_verified=false; // may take existing + may place carried
    int32_t equipment_target=-1;       // quick transfer of equippable item: 5..8 or 45

    bool enchant_menu=false,enchant_input_verified=false;
    bool merchant_menu=false,merchant_input_verified=false,merchant_take_verified=false;
    bool anvil_menu=false,anvil_take_verified=false,anvil_repair_input_verified=false,anvil_repair=false;
    uint16_t anvil_material_used=0; // 0 legacy single consumption; explicit for material stacks
    bool smith_menu=false,smith_input_verified=false,smith_take_verified=false;
    bool grindstone_menu=false,grindstone_input_verified=false,grindstone_take_verified=false;
    bool cartography_menu=false,cartography_input_verified=false,cartography_take_verified=false;
    bool beacon_menu=false,beacon_input_verified=false;
    bool loom_menu=false,loom_input_verified=false,loom_take_verified=false;
    bool brewing_menu=false,brew_input_verified=false;
    bool stonecut_menu=false,stonecut_result_verified=false;
    uint8_t workstation_route=0;uint16_t workstation_input_mask=0; // 1 exact input mask, 2 player opposite, 3 crafting grid/fallback
    int8_t stonecut_transfer_route=-1; // 0 accepted recipe input, 1 ordinary player storage
    bool crafting_table_menu=false;
    uint16_t craft_table_mask=0;
    // Allocated only for explicit 3x3/smithing transactions; cardinality <=1.
    std::vector<CraftTableProjection> craft_table{};
    bool furnace_input_verified=false;
    int8_t furnace_transfer_route=-1; // 0 smelt, 1 fuel, 2 player main/hotbar
    bool furnace_bucket=false;
    bool furnace_menu=false; // verified exact 39-slot furnace layout
    uint16_t generic_chest_slots=0; // verified generic menu storage slots, 9..54
    uint32_t stack_limit=0; // 0 unknown; session-owned exact registry rule for same-item merge only
    int32_t craft_input_slot=-1;
    ItemStack craft_input{};
    bool craft_rule_verified=false;
    uint8_t craft_input_mask=0;
    std::array<ItemStack,4> craft_grid{},craft_grid_remainders{};
    std::string text{}; // passed to protocol/signing layer; not a fabricated signed chat packet
};
// Exact bounded projection for ordinary component-free player inventory
// click. Shared by local client and hashed wire encoding; no server ACK.
struct SlotChange {uint16_t slot;ItemStack after;};
size_t drag_menu_slot_count(const GameplayEvent&);
bool drag_target_slot_allowed(const GameplayEvent&,size_t);
bool predict_drag_end(const GameplayEvent&,std::vector<SlotChange>&,ItemStack&);
bool predict_generic_transfer(const GameplayEvent&,std::vector<SlotChange>&);
bool predict_pickup_all(const GameplayEvent&,std::vector<SlotChange>&,ItemStack&);
bool predict_player_click(const GameplayEvent&,ItemStack& slot_after,ItemStack& cursor_after);
// Single verified ingredient (count1), no remainder, observed output and
// empty cursor. Output/input become empty; cursor receives observed result.
bool predict_merchant_take(const GameplayEvent&,ItemStack&);
bool predict_anvil_take(const GameplayEvent&,ItemStack&);
ItemStack anvil_second_after(const GameplayEvent&);
bool predict_smith_take(const GameplayEvent&,ItemStack&);
bool predict_grindstone_take(const GameplayEvent&,ItemStack&);
bool predict_cartography_take(const GameplayEvent&,ItemStack&);
bool predict_loom_take(const GameplayEvent&,ItemStack&);
bool loom_result_stays(const GameplayEvent&);
bool predict_stonecut_take(const GameplayEvent&,ItemStack&);
bool stonecut_result_stays(const GameplayEvent&);
bool predict_stonecut_quick_take(const GameplayEvent&,std::vector<SlotChange>&);
bool craft_result_stays(const GameplayEvent&);
ItemStack craft_input_after(ItemStack input,ItemStack remainder={});
bool predict_table_take(const GameplayEvent&,ItemStack&);
bool predict_craft_take(const GameplayEvent&,ItemStack& cursor_after);
bool predict_craft_quick_take(const GameplayEvent&,std::vector<SlotChange>&);
using GameplayEmit = bool (*)(void*, const GameplayEvent&);
using AnvilRepairQuery=uint32_t(*)(void*,uint32_t base,uint32_t material); // exact max durability or zero unknown
using EnchantmentNameQuery=bool(*)(void*,uint32_t,std::string&);
using PlayerTransferQuery=bool(*)(void*,uint32_t);
using MountGearQuery=int(*)(void*,int32_t entity_id,uint32_t entity_type,uint8_t kind,size_t menu_slot,uint32_t item);
using EquipmentSlotQuery=int(*)(void*,uint32_t); // -1 unknown, 0 ordinary, 5..8 armor, 45 offhand
using StorageFitQuery=bool(*)(void*,uint32_t);
using ItemMaxDamageQuery=uint32_t(*)(void*,uint32_t);
using ItemBareHandQuery=bool(*)(void*,uint32_t);
using InteractionClassQuery=int(*)(void*,uint32_t); // -1 unknown, otherwise capability flags
using ItemFuelQuery=int(*)(void*,uint32_t,int kind); // -1 unknown, 0 no, 1 yes
constexpr bool ordinary_storage_size(size_t n){return n==5||(n>=9&&n<=54&&n%9==0);}
using EnchantItemQuery=bool(*)(void*,uint32_t);
using SmithSlotQuery=bool(*)(void*,size_t,uint32_t);
using SmithRecipeQuery=bool(*)(void*,const std::array<ItemStack,3>&,ItemStack);
using BannerNameQuery=bool(*)(void*,uint32_t,std::string&);
using BannerTagQuery=bool(*)(void*,const std::string&,std::vector<uint32_t>&);
using PotionHashQuery=bool(*)(void*,uint32_t,uint32_t&);
using FurnaceSlotQuery=bool(*)(void*,uint32_t menu_type,size_t slot,uint32_t item);
using EntityBoundsResolver = bool (*)(void*,const EntityState&,Box&); // verified local hitbox relative to feet
using StackLimitQuery = uint32_t (*)(void*,uint32_t item);
// Explicit local verified single-input recipe rule, no default.
using CraftingRuleQuery = bool (*)(void*,uint32_t input,uint32_t output,int32_t output_count);
// Exact owner-verified 2x2 grid rule; every occupied input count1, no remainder.
using CraftTableRemainderQuery=bool(*)(void*,const std::array<ItemStack,9>&,ItemStack,std::array<ItemStack,9>&);
using CraftTableRuleQuery=bool(*)(void*,const std::array<ItemStack,9>&,ItemStack);
using CraftGridRuleQuery = bool (*)(void*,const std::array<ItemStack,4>& grid,ItemStack result);
using CraftGridRemainderQuery = bool (*)(void*,const std::array<ItemStack,4>& grid,ItemStack result,std::array<ItemStack,4>& remaining);

class Gameplay {
public:
    static constexpr size_t max_entities=256, max_slots=256, max_chat=128;
    static constexpr double tick_seconds=0.05;
    void set_emitter(GameplayEmit emit,void* context=nullptr);
    bool set_movement_tuning(MovementTuning);
    const MovementTuning& movement_tuning()const{return movement_tuning_;}
    void set_entity_bounds(EntityBoundsResolver query,void* context=nullptr){entity_bounds_=query;entity_bounds_context_=context;}
    void reset();
    // Same connection respawn/dimension change: no old world readiness or actions.
    bool reset_dimension(uint8_t keep);
    // Absolute spawn for neutral fixtures or server state's initial location.
    bool spawn(Vec3 pos,float yaw=0,float pitch=0);
    // Relative position/rotation low 5 flags. Protocol must resolve unsupported velocity flags first.
    bool server_teleport(int32_t id,Vec3 pos,float yaw,float pitch,uint8_t relative_mask=0);
    // 779 pose and velocity operands, low 9 relative bits; blocks/tick.
    // Unknown flag and out-of-model velocity reject transactionally.
    bool server_teleport_motion(int32_t id,Vec3 pos,Vec3 delta,float yaw,float pitch,uint16_t relative_mask);
    // Fixed-step simulation; input look consumed once per call, >250ms backlog clipped.
    // Returns simulated ticks, authoritative server teleports never blocked by local collision.
    unsigned update(double seconds,const Input&, const WorldQuery&);
    const PlayerState& player() const { return player_; }
    bool ready() const { return ready_; }
    bool dead()const{return dead_;}
    void server_health(float health);
    bool server_vitals(float health,uint32_t food,float saturation);
    bool player_vitals_known()const{return player_vitals_known_;}
    uint32_t player_food()const{return player_food_;}
    float player_saturation()const{return player_saturation_;}
    bool observed_use_effects(float& speed,bool& can_sprint)const;
    bool hunger_allows_sprint()const{return !player_vitals_known_||!movement_tuning_.abilities_known||movement_tuning_.may_fly||player_food_>6||vehicle_id_>=0;}
    bool request_respawn(); // explicit user intent, only after authoritative death
    double player_scale()const{return movement_tuning_.scale;}
    bool sleeping()const{return movement_tuning_.sleeping_known&&movement_tuning_.sleeping&&!dead_;}
    bool wake_pending()const{return wake_pending_;}
    bool request_wake();
    double eye_y() const { return player_.position.y+(sleeping()?.2:((player_.swimming||player_.gliding)?.4:player_.crouching?1.27:1.62)*player_scale()); }
    Vec3 direction() const;
    bool server_rotation(float yaw,bool relative_yaw,float pitch,bool relative_pitch);
    bool server_look_at(Vec3 target,bool from_eyes);
    BlockHit target(const WorldQuery&,double reach=0,bool* clear_to_end=nullptr) const;
    bool crosshair_entity(const WorldQuery&,int32_t& id,Vec3& offset) const;
    bool select_slot(int32_t slot);
    bool server_held_slot(int32_t slot);
    int32_t selected_slot() const { return selected_; }
    bool dig(EventKind action,const BlockHit&);
    bool use_block(const BlockHit&,int32_t hand=0);
    bool use_item(int32_t hand=0,bool server_decides=false);
    bool item_use_pending()const{return item_use_pending_;}
    int32_t item_use_hand()const{return item_use_pending_?item_use_hand_:-1;}
    bool server_item_use_complete(); // authoritative local USE_ITEM_COMPLETE, no inventory prediction
    uint32_t item_use_completions()const{return item_use_completions_;}
    bool release_item();
    bool interact_entity(int32_t id,Vec3 relative_point,bool secondary=false,int32_t hand=0);
    // Cumulative sequence receipt, not a successful block mutation. World data is authoritative.
    bool server_block_ack(int32_t sequence);
    int32_t block_sequence() const { return next_sequence_; }
    int32_t acknowledged_block_sequence() const { return block_ack_; }
    size_t pending_block_actions() const { return size_t(next_sequence_-block_ack_); }
    bool swing(int32_t hand=0);
    bool punch(); // explicit user attack intent, no named entity
    // User-selected hotbar only. No local drop or automatic pickup.
    bool drop_selected(bool entire_stack=false);
    bool hotbar_item(size_t hotbar_slot,ItemStack& item,bool& projected)const;
    // Deterministic click projections, unlike a pending drop, are usable for
    // ordinary server-validated gameplay. They are never server receipts.
    bool action_hotbar_item(size_t hotbar_slot,ItemStack& item)const;
    bool action_offhand_item(ItemStack& item)const;
    bool server_pickup_notice(int32_t item_entity,int32_t player_entity,int32_t amount);
    const PickupNotice& pickup_notice()const{return pickup_notice_;}
    bool attack_entity(int32_t id,double reach=0);
    bool server_player_motion(Vec3 velocity,bool additive=false);
    bool server_vehicle(int32_t entity_id,bool controlled=false);
    bool server_vehicle_correction(int32_t entity_id,Vec3,float yaw,float pitch);
    bool vehicle_locally_controlled()const{return vehicle_controlled_;}
    int32_t vehicle_id()const{return vehicle_id_;}
    bool set_mount_capabilities(int32_t current_vehicle,bool jump_allowed,bool inventory_allowed,uint8_t kind);
    bool mount_jump_available()const{return mount_jump_allowed_&&vehicle_id_>=0&&!sleeping()&&!dead_;}
    float mount_jump_charge()const{return mount_jump_charge_;}
    bool mount_inventory_available()const{return mount_inventory_allowed_&&vehicle_id_>=0&&!sleeping()&&!dead_;}
    bool mount_inventory_pending()const{return mount_inventory_pending_;}
    bool request_mount_inventory();
    bool open_mount_container(int32_t id,int32_t state,uint8_t columns,int32_t entity,uint8_t kind);
    bool mount_container()const{return container_id_>0&&mount_menu_;}
    uint8_t mount_columns()const{return mount_container()?mount_columns_:0;}
    uint8_t mount_kind()const{return mount_container()?mount_menu_kind_:0;}
    int32_t mount_entity()const{return mount_container()?mount_menu_entity_:-1;}

    bool send_chat(const std::string&);
    bool receive_chat(const std::string&,uint64_t* revision=nullptr);
    bool delete_chat(uint64_t revision);
    uint64_t chat_history_revision()const{return chat_history_revision_;}
    const std::vector<std::string>& chat_history() const { return chat_; }
    // Server snapshots are authoritative. No speculative inventory mutation.
    bool open_container(int32_t id,int32_t state,size_t slots,size_t generic_chest_slots=0,uint32_t menu_type=UINT32_MAX);
    void set_furnace_slot_query(FurnaceSlotQuery query,void* context=nullptr){furnace_query_=query;furnace_context_=context;}
    bool request_edit_book(int32_t slot,const std::vector<std::string>& pages,const std::string& title,uint32_t expected_hash);
    bool book_edit_pending()const{return book_edit_pending_;}
    bool book_edit_timed_out()const{return book_edit_timed_out_;}
    bool lectern_container()const{return container_id_>0&&active_menu_type_==18&&slot_count_==1;}
    const BookContent* lectern_book()const;
    int32_t lectern_page()const;
    bool request_lectern_page(size_t index);
    bool request_lectern_take();
    bool lectern_take_pending()const{return lectern_take_pending_;}
    bool lectern_page_pending()const{return lectern_page_pending_;}
    uint32_t lectern_book_revision()const{return lectern_book_revision_;}
    bool enchanting_container()const{return container_id_>0&&enchant_menu_;}
    void set_enchantment_name_query(EnchantmentNameQuery q,void* context=nullptr);
    void set_potion_name_query(BannerNameQuery q,void* context=nullptr);
    void set_cooldown_item_name_query(BannerNameQuery q,void* context=nullptr){cooldown_item_name_query_=q;cooldown_item_context_=context;}
    bool server_item_cooldown(const std::string& group,int32_t ticks);
    uint32_t item_cooldown_ticks(const ItemStack&)const;
    void set_player_transfer_query(PlayerTransferQuery q,void* context=nullptr){player_transfer_query_=q;player_transfer_context_=context;}
    void set_equipment_slot_query(EquipmentSlotQuery q,void* context=nullptr){equipment_slot_query_=q;equipment_slot_context_=context;}
    void set_mount_gear_query(MountGearQuery q,void* context=nullptr){mount_gear_query_=q;mount_gear_context_=context;}
    bool mount_gear_actionable(size_t slot)const;
    void set_storage_fit_query(StorageFitQuery q,void* context=nullptr){storage_fit_query_=q;storage_fit_context_=context;}
    void set_item_max_damage_query(ItemMaxDamageQuery q,void* context=nullptr){item_max_damage_query_=q;item_max_damage_context_=context;}
    void set_item_fuel_query(ItemFuelQuery q,void* context=nullptr){item_fuel_query_=q;item_fuel_context_=context;}
    void set_item_bare_hand_query(ItemBareHandQuery q,void* context=nullptr){item_bare_hand_query_=q;item_bare_hand_context_=context;}
    bool item_bare_hand_equivalent(const ItemStack& item)const{return item.complete&&item.hashable()&&item.count&&item_bare_hand_query_&&item_bare_hand_query_(item_bare_hand_context_,item.item);}
    void set_interaction_queries(InteractionClassQuery item,InteractionClassQuery block,void* context=nullptr){item_interaction_query_=item;block_interaction_query_=block;interaction_context_=context;}
    int item_interaction_class(const ItemStack& item)const{return item.count&&item.hashable()&&item_interaction_query_?item_interaction_query_(interaction_context_,item.item):-1;} // bit1 held, bit2 useOn override
    int block_interaction_class(uint32_t state)const{return block_interaction_query_?block_interaction_query_(interaction_context_,state):-1;} // 0 ordinary, 1 interaction override
    double attack_charge()const; // -1 unknown; presentation only

    uint32_t item_max_damage(const ItemStack& item)const;
    bool enchantment_name(uint32_t id,std::string& name)const{return enchant_name_query_&&enchant_name_query_(enchant_name_context_,id,name);}
    bool shulker_container()const{return ordinary_container()&&active_menu_type_==21;}
    void set_enchant_item_query(EnchantItemQuery q,void* context=nullptr){enchant_item_query_=q;enchant_item_context_=context;}
    bool enchant_option(size_t index,int32_t& cost,int32_t& clue,int32_t& level)const;
    bool request_enchant_option(size_t index);
    bool merchant_container()const{return container_id_>0&&merchant_menu_;}
    bool set_merchant_offers(int32_t,std::vector<MerchantOffer>,MerchantStatus);
    size_t merchant_offer_count()const{return merchant_container()&&merchant_offer_window_==container_id_?merchant_offers_.size():0;}
    bool merchant_offer(size_t,MerchantOfferView&)const;
    bool request_trade_offer(size_t);
    size_t trade_browse_index()const{return merchant_browse_;}
    void browse_trade(int direction); // local UI only, no packet
    int32_t selected_trade()const{return merchant_selected_;}
    const MerchantStatus& merchant_status()const{return merchant_status_;}
    bool can_take_trade_result()const;
    void set_anvil_repair_query(AnvilRepairQuery q,void* context=nullptr){anvil_repair_query_=q;anvil_repair_context_=context;}
    bool anvil_container()const{return container_id_>0&&anvil_menu_;}
    bool request_anvil_rename(const std::string&);
    bool can_take_anvil_result()const;
    void server_experience_level(uint32_t level){experience_level_=level;experience_known_=true;}
    bool smithing_container()const{return container_id_>0&&smith_menu_;}
    bool grindstone_container()const{return container_id_>0&&grindstone_menu_;}
    bool can_take_grindstone_result()const;
    bool cartography_container()const{return container_id_>0&&cartography_menu_;}
    bool can_take_cartography_result()const;
    bool beacon_container()const{return container_id_>0&&beacon_menu_;}
    bool beacon_state(int32_t& level,int32_t& primary,int32_t& secondary)const;
    bool beacon_effect_allowed(int32_t primary,int32_t secondary=-1)const;
    bool request_beacon_effect(int32_t primary,int32_t secondary=-1);
    bool beacon_pending()const{return beacon_pending_;}
    bool beacon_payment_ready()const{return beacon_container()&&container_known_&&!beacon_pending_&&!cursor_.count&&slots_[0].count==1&&beacon_eligible(slots_[0]);}
    void set_banner_queries(BannerNameQuery,BannerTagQuery,void* context=nullptr);
    void set_trim_queries(BannerNameQuery material,BannerNameQuery pattern,void* context=nullptr);
    bool trim_material_name(uint32_t id,std::string& name)const{return trim_material_query_&&trim_material_query_(trim_context_,id,name);}
    bool trim_pattern_name(uint32_t id,std::string& name)const{return trim_pattern_query_&&trim_pattern_query_(trim_context_,id,name);}
    bool loom_container()const{return container_id_>0&&loom_menu_;}
    size_t loom_option_count()const;
    bool loom_options(std::vector<uint32_t>&)const;
    bool loom_pattern_name(uint32_t id,std::string& name)const{return banner_name_query_&&banner_name_query_(banner_context_,id,name);}
    bool loom_option(size_t index,uint32_t& pattern,std::string& name)const;
    bool request_loom_pattern(size_t index);
    bool can_take_loom_result()const;

    void set_smithing_queries(SmithSlotQuery slot,SmithRecipeQuery recipe,void* context=nullptr){smith_slot_query_=slot;smith_recipe_query_=recipe;smith_context_=context;}
    bool can_take_smithing_result()const;
    bool brewing_container()const{return container_id_>0&&brewing_menu_;}
    void set_potion_hash_query(PotionHashQuery q,void* context=nullptr);
    bool stonecutter_container()const{return container_id_>0&&stonecut_menu_;}
    void set_recipe_tag_query(RecipeTagQuery q,void* context=nullptr){recipe_tag_query_=q;recipe_tag_context_=context;}
    void set_recipe_catalog(std::vector<RecipePropertyItems>,std::vector<StonecutRecipe>);
    bool stonecut_option(size_t index,ItemStack&)const;
    bool request_stonecut_option(size_t index);
    bool recipe_property_accepts(const std::string&,uint32_t item)const;
    int recipe_property_contains(const std::string&,uint32_t item)const;
    size_t stonecut_option_count()const;
    bool table_container()const{return container_id_>0&&craft_table_menu_;}
    void set_craft_table_rule_query(CraftTableRuleQuery query,void* context=nullptr){craft_table_query_=query;craft_table_context_=context;}
    void set_craft_table_remainder_query(CraftTableRemainderQuery query,void* context=nullptr){craft_table_remainder_query_=query;craft_table_remainder_context_=context;}
    bool furnace_container()const{return container_id_>0&&furnace_menu_;}
    bool menu_slot_actionable(size_t slot)const;
    bool container_property(int32_t id,int32_t key,int32_t value);
    bool menu_property(size_t key,int32_t& value)const;
    bool ordinary_container()const{return container_id_>0&&generic_chest_slots_!=0;}
    bool container_snapshot(int32_t id,int32_t state,const ItemStack* slots,size_t n,ItemStack cursor={});
    bool container_slot(int32_t id,int32_t state,size_t slot,ItemStack stack);
    bool request_click(int32_t slot,int32_t button,int32_t mode,bool allow_server_directed=false);
    bool server_directed_result_source(int32_t slot)const;
    bool server_directed_actionable(int32_t slot,int32_t button,int32_t mode)const;
    bool request_server_directed_click(int32_t slot,int32_t button,int32_t mode);
    bool server_directed_pending()const{return server_directed_pending_;}
    bool server_directed_timed_out()const{return server_directed_timed_out_;}
    bool can_toggle_flight()const{return movement_tuning_.abilities_known&&movement_tuning_.may_fly&&!movement_tuning_.spectator;}
    bool request_flight(bool enable);
    bool can_start_glide()const;
    bool request_glide();
    bool creative_mode()const{return movement_tuning_.abilities_known&&movement_tuning_.creative&&!movement_tuning_.spectator;}
    uint32_t creative_item_limit(uint32_t item)const;
    // Explicit user-selected default stack or empty slot, only in observed
    // creative mode. No local or fabricated admission to creative mode.
    bool creative_set_slot(int32_t slot,ItemStack item);
    bool begin_drag(bool one_per_slot);
    bool add_drag_slot(size_t);
    bool end_drag();
    bool drag_active()const{return drag_active_;}
    // Caller owns authoritative registry data and exact item ID mapping for this
    // session; unknown returns zero. Reset clears callback to avoid stale IDs.
    void set_stack_limit_query(StackLimitQuery query,void* context=nullptr){stack_limit_query_=query;stack_limit_context_=context;}
    void set_crafting_rule_query(CraftingRuleQuery query,void* context=nullptr){craft_rule_query_=query;craft_rule_context_=context;}
    void set_craft_grid_rule_query(CraftGridRuleQuery query,void* context=nullptr){craft_grid_query_=query;craft_grid_context_=context;}
    void set_craft_grid_remainder_query(CraftGridRemainderQuery query,void* context=nullptr){craft_grid_remainder_query_=query;craft_grid_remainder_context_=context;}
    void set_recipe_guide_queries(RecipeGuideCountQuery count,RecipeGuideEntryQuery entry,RecipeGuideChoiceQuery choice,void* context=nullptr){recipe_guide_count_=count;recipe_guide_entry_=entry;recipe_guide_choice_=choice;recipe_guide_context_=context;}
    size_t recipe_guide_count(bool table)const{return recipe_guide_count_?recipe_guide_count_(recipe_guide_context_,table):0;}
    bool recipe_guide(size_t i,bool table,RecipeGuideEntry& out)const{return recipe_guide_entry_&&recipe_guide_entry_(recipe_guide_context_,i,table,out);}
    bool recipe_guide_choice(size_t i,bool table,size_t ingredient,size_t alternative,uint32_t& out)const{return recipe_guide_choice_&&recipe_guide_choice_(recipe_guide_context_,i,table,ingredient,alternative,out);}

    bool can_take_crafting_result()const;
    bool update_server_recipes(std::vector<ServerRecipeEntry>,bool replace);
    bool remove_server_recipes(const std::vector<uint32_t>& ids);
    // RecipeBookType enum from the matching Vanilla menu registry.
    int recipe_book_type()const{return container_id_==0&&slot_count_==46?0:table_container()?0:furnace_container()?(active_menu_type_==15?1:active_menu_type_==11?2:active_menu_type_==23?3:-1):-1;}
    size_t server_recipe_count()const;
    uint32_t server_recipe_revision()const{return server_recipe_revision_;}
    std::vector<uint32_t> server_recipe_ids()const;
    const ServerRecipeEntry* server_recipe_by_id(uint32_t id)const;
    const ServerRecipeEntry* server_recipe(size_t index)const;
    bool request_place_recipe(uint32_t id,bool maximum=false);
    bool recipe_place_pending()const{return recipe_place_pending_;}
    bool recipe_place_timed_out()const{return recipe_place_timed_out_;}
    bool server_ghost_recipe(int32_t container,ServerRecipeEntry display);
    const ServerRecipeEntry* ghost_recipe()const{return ghost_recipe_known_?&ghost_recipe_:nullptr;}
    bool server_cursor(ItemStack item);
    bool invalidate_container(int32_t id);
    bool request_close_container();
    bool server_close_container(int32_t id);
    bool container_known()const { return container_known_; }
    bool slot_predicted(size_t i)const{return i<slot_count_&&slot_predictions_[i];}
    bool cursor_predicted()const{return cursor_prediction_;}
    bool crafting_result_known()const{return (container_id_==0||table_container())&&container_known_&&craft_result_known_;}
    int32_t container_id() const { return container_id_; }
    int32_t container_state() const { return container_state_; }
    size_t slot_count() const { return slot_count_; }
    const ItemStack* slots() const { return slots_.data(); }
    const ItemStack& cursor()const { return cursor_; }
    // Read-only independent player inventory cache for HUD while another menu is active.
    // Does not authorize clicks until an active authoritative window exists.
    bool player_inventory_known() const { return player_inventory_known_; }
    bool player_inventory_slot_known(size_t slot)const{return slot<player_inventory_seen_.size()&&player_inventory_seen_[slot];}
    // Direct server inventory packet has no active menu state ID. Retain the
    // observed slot for HUD, but do not infer a new click-authorizing state.
    bool server_player_inventory_slot(size_t menu_slot,ItemStack);
    void invalidate_player_inventory_slot(size_t menu_slot);
    const std::array<ItemStack,46>& player_inventory() const { return player_inventory_; }
    bool player_inventory_snapshot(int32_t state,const ItemStack*,size_t);
    bool player_inventory_slot(int32_t state,size_t,ItemStack);
    void invalidate_player_inventory(){player_inventory_known_=false;player_inventory_seen_.fill(false);player_inventory_projected_.fill(false);hotbar_drop_predictions_.fill(false);}
    bool upsert_entity(const EntityState&,bool snap=false);
    bool server_entity_path(const EntityState&,const std::vector<EntityPathStep>&,bool start_immediately);
    bool server_entity_rotation(int32_t id,float yaw,float pitch,bool on_ground);
    bool server_head_rotation(int32_t id,float yaw);
    bool move_entity(int32_t id,Vec3 delta);
    bool server_entity_motion(int32_t id,Vec3 velocity,bool additive=false);
    bool remove_entity(int32_t id);
    const std::vector<EntityState>& entities() const { return entities_; }
private:
    EntityBoundsResolver entity_bounds_=nullptr;void* entity_bounds_context_=nullptr;
    PlayerState player_{},transition_basis_{};
    bool mount_jump_allowed_=false,mount_inventory_allowed_=false,mount_inventory_pending_=false,mount_jump_held_=false,mount_jump_charging_=false;
    int32_t mount_jump_ticks_=0;unsigned mount_inventory_ticks_=0;float mount_jump_charge_=0;uint8_t mount_capability_kind_=0;
    bool mount_menu_=false;uint8_t mount_columns_=0,mount_menu_kind_=0;int32_t mount_menu_entity_=-1;
    void clear_mount_capabilities();void clear_mount_menu();void tick_mount_input(bool jump);
    int32_t vehicle_id_=-1;Vec3 vehicle_offset_{};float vehicle_offset_yaw_=0;bool vehicle_offset_known_=false,vehicle_controlled_=false,vehicle_prediction_active_=false,vehicle_step_ready_=false;
    Vec3 vehicle_pose_{},vehicle_velocity_{},vehicle_authority_{};float vehicle_yaw_=0,vehicle_pitch_=0;double vehicle_turn_=0;
    bool vehicle_left_paddle_=false,vehicle_right_paddle_=false;
    bool step_boat(EntityState&,const Input&,const WorldQuery&);
    void clear_vehicle_prediction();
    MovementTuning movement_tuning_{};
    bool transition_basis_known_=false;
    bool player_vitals_known_=false;uint32_t player_food_=20;float player_saturation_=5;
    bool wake_pending_=false;unsigned wake_pending_ticks_=0;
    bool ready_=false, confirm_pending_=false,dead_=false,respawn_requested_=false,item_use_pending_=false;int32_t item_use_hand_=-1;
    uint32_t item_use_completions_=0;
    int32_t confirm_id_=0, selected_=0, next_sequence_=0, block_ack_=0;
    double remainder_=0;
    GameplayEmit emit_=nullptr; void* emit_context_=nullptr;
    StackLimitQuery stack_limit_query_=nullptr;void* stack_limit_context_=nullptr;
    CraftingRuleQuery craft_rule_query_=nullptr;void* craft_rule_context_=nullptr;
    CraftGridRuleQuery craft_grid_query_=nullptr;void* craft_grid_context_=nullptr;
    CraftGridRemainderQuery craft_grid_remainder_query_=nullptr;void* craft_grid_remainder_context_=nullptr;
    RecipeGuideCountQuery recipe_guide_count_=nullptr;RecipeGuideEntryQuery recipe_guide_entry_=nullptr;RecipeGuideChoiceQuery recipe_guide_choice_=nullptr;void* recipe_guide_context_=nullptr;
    std::vector<EntityState> entities_{};
    struct VisualPath {Vec3 start{};double elapsed_ticks=0,delay_ticks=0;std::vector<EntityPathStep> steps;};
    std::map<int32_t,VisualPath> entity_paths_;
    PickupNotice pickup_notice_{};
    std::vector<std::string> chat_{};std::vector<uint64_t> chat_row_revisions_{};uint64_t chat_next_revision_=0,chat_history_revision_=0;
    std::array<ItemStack,max_slots> slots_{};
    ItemStack cursor_{};
    std::array<bool,max_slots> slot_predictions_{};bool cursor_prediction_=false;
    std::array<ItemStack,46> player_inventory_{};
    std::array<bool,46> player_inventory_seen_{},player_inventory_projected_{};
    std::array<ItemStack,9> hotbar_drop_items_{};std::array<bool,9> hotbar_drop_predictions_{};
    int32_t player_inventory_state_=0;bool player_inventory_state_known_=false;
    bool player_inventory_known_=false;
    int32_t container_id_=-1, container_state_=0;
    size_t slot_count_=0,generic_chest_slots_=0;
    bool drag_active_=false,drag_one_=false;std::vector<uint16_t> drag_slots_;
    void clear_drag(){drag_active_=false;drag_slots_.clear();}
    bool drag_slot_allowed(size_t)const;
    void fill_drag_layout(GameplayEvent&)const;
    uint32_t drag_stack_limit()const;
    bool enchant_menu_=false,enchant_pending_=false;EnchantmentNameQuery enchant_name_query_=nullptr;void* enchant_name_context_=nullptr;
    EnchantItemQuery enchant_item_query_=nullptr;void* enchant_item_context_=nullptr;
    PlayerTransferQuery player_transfer_query_=nullptr;void* player_transfer_context_=nullptr;
    MountGearQuery mount_gear_query_=nullptr;void* mount_gear_context_=nullptr;
    EquipmentSlotQuery equipment_slot_query_=nullptr;void* equipment_slot_context_=nullptr;
    StorageFitQuery storage_fit_query_=nullptr;void* storage_fit_context_=nullptr;
    ItemMaxDamageQuery item_max_damage_query_=nullptr;void* item_max_damage_context_=nullptr;
    ItemFuelQuery item_fuel_query_=nullptr;void* item_fuel_context_=nullptr;
    ItemBareHandQuery item_bare_hand_query_=nullptr;void* item_bare_hand_context_=nullptr;
    InteractionClassQuery item_interaction_query_=nullptr,block_interaction_query_=nullptr;void* interaction_context_=nullptr;
    uint32_t attack_age_ticks_=1000;
    bool furnace_eligible(size_t,const ItemStack&)const;
    int furnace_route(const ItemStack&)const;
    bool equipment_click_allowed(size_t,const ItemStack&)const;
    bool mount_gear_click_allowed(size_t slot,const ItemStack& carried)const;
    bool storage_fit(ItemStack item)const{return !item.count||(item.hashable()&&storage_fit_query_&&storage_fit_query_(storage_fit_context_,item.item));}
    bool enchant_eligible(size_t,ItemStack)const;
    void resolve_enchantment_hash(ItemStack&)const;
    bool merchant_menu_=false,merchant_result_known_=false;int32_t merchant_offer_window_=-1,merchant_selected_=-1;size_t merchant_browse_=0;
    std::vector<MerchantOffer> merchant_offers_;MerchantStatus merchant_status_{};
    bool prepare_merchant_take(GameplayEvent&)const;
    bool merchant_input_eligible(size_t,ItemStack)const;
    void clear_merchant();
    bool anvil_menu_=false,anvil_result_known_=false,anvil_rename_pending_=false,experience_known_=false;
    uint32_t experience_level_=0;std::string anvil_requested_name_;
    AnvilRepairQuery anvil_repair_query_=nullptr;void* anvil_repair_context_=nullptr;
    bool anvil_repair_eligible(ItemStack)const;
    bool prepare_anvil_repair(GameplayEvent&)const;
    bool prepare_anvil_take(GameplayEvent&)const;
    bool smith_menu_=false,smith_result_known_=false,grindstone_menu_=false,grindstone_result_known_=false,cartography_menu_=false,cartography_result_known_=false,beacon_menu_=false,beacon_pending_=false,loom_menu_=false,loom_result_known_=false;SmithSlotQuery smith_slot_query_=nullptr;SmithRecipeQuery smith_recipe_query_=nullptr;void* smith_context_=nullptr;
    bool prepare_smith_take(GameplayEvent&)const;
    bool prepare_grindstone_take(GameplayEvent&)const;
    bool grindstone_eligible(ItemStack)const;
    bool cartography_eligible(size_t,const ItemStack&)const;
    bool beacon_eligible(const ItemStack&)const;
    bool loom_eligible(size_t,const ItemStack&)const;
    bool prepare_loom_take(GameplayEvent&)const;
    void resolve_banner_hash(ItemStack&)const;
    void resolve_trim_hash(ItemStack&)const;
    void resolve_use_cooldown_hash(ItemStack&)const;
    void tick_item_cooldowns();
    BannerNameQuery potion_name_query_=nullptr,cooldown_item_name_query_=nullptr;void* potion_name_context_=nullptr;void* cooldown_item_context_=nullptr;
    struct ItemCooldownState {std::string group;uint32_t ticks=0;};std::vector<ItemCooldownState> item_cooldowns_;
    bool smith_eligible(size_t,const ItemStack&)const;
    bool smith_trim_result(const std::array<ItemStack,3>&,const ItemStack&)const;
    BannerNameQuery trim_material_query_=nullptr,trim_pattern_query_=nullptr;void* trim_context_=nullptr;
    BannerNameQuery banner_name_query_=nullptr;BannerTagQuery banner_tag_query_=nullptr;void* banner_context_=nullptr;
    bool prepare_cartography_take(GameplayEvent&)const;
    bool brewing_menu_=false;PotionHashQuery potion_hash_query_=nullptr;void* potion_hash_context_=nullptr;
    void resolve_potion_hash(ItemStack&)const;
    bool brew_eligible(size_t,ItemStack)const;
    bool stonecut_menu_=false,stonecut_result_known_=false;int32_t selected_stonecut_=-1;
    bool recipe_catalog_known_=false;std::vector<RecipePropertyItems> recipe_properties_;std::vector<StonecutRecipe> stonecut_recipes_;
    RecipeTagQuery recipe_tag_query_=nullptr;void* recipe_tag_context_=nullptr;
    int stonecut_matches(const StonecutRecipe&,uint32_t item)const;
    bool craft_table_menu_=false;CraftTableRuleQuery craft_table_query_=nullptr;void* craft_table_context_=nullptr;
    CraftTableRemainderQuery craft_table_remainder_query_=nullptr;void* craft_table_remainder_context_=nullptr;
    bool furnace_menu_=false;uint32_t active_menu_type_=UINT32_MAX;
    FurnaceSlotQuery furnace_query_=nullptr;void* furnace_context_=nullptr;
    std::array<int32_t,32> menu_properties_{};std::array<bool,32> menu_property_known_{};
    size_t menu_player_base()const{return mount_container()?2+3*size_t(mount_columns_):loom_container()?4:beacon_container()?1:(grindstone_container()||cartography_container())?3:enchanting_container()?2:merchant_container()?3:anvil_container()?3:smithing_container()?4:brewing_container()?5:stonecutter_container()?2:table_container()?10:furnace_container()?3:generic_chest_slots_;}
    bool mapped_menu()const{return mount_container()||ordinary_container()||grindstone_container()||cartography_container()||beacon_container()||loom_container()||furnace_container()||table_container()||stonecutter_container()||brewing_container()||smithing_container()||anvil_container()||merchant_container()||enchanting_container();}
    void update_chest_player_slot(size_t slot,ItemStack,bool projected);
    void reconcile_chest_player_slot(size_t player_slot,ItemStack);
    bool container_known_=false,craft_result_known_=false;
    uint32_t server_recipe_revision_=0;std::vector<ServerRecipeEntry> server_recipes_;ServerRecipeEntry ghost_recipe_{};bool ghost_recipe_known_=false,recipe_place_pending_=false,recipe_place_timed_out_=false;unsigned recipe_pending_ticks_=0;uint32_t recipe_pending_id_=UINT32_MAX;
    bool recipe_matches_menu(const ServerRecipeEntry&)const;
    bool plan_workstation_quick(GameplayEvent&)const;
    bool server_directed_result_status(int32_t slot,bool& known)const;
    void server_directed_result_inputs(int32_t slot,unsigned& begin,unsigned& end)const;
    void server_directed_observed(int32_t slot=-1,bool complete=false);
    void server_directed_tick();
    void clear_server_directed();
    bool server_directed_pending_=false,server_directed_seen_=false,server_directed_timed_out_=false;unsigned server_directed_ticks_=0,server_directed_quiet_=0;
    int32_t server_directed_source_=-1,server_directed_destination_=-1;unsigned server_directed_input_begin_=0,server_directed_input_end_=0;bool server_directed_source_seen_=false,server_directed_destination_seen_=false,server_directed_cursor_required_=false,server_directed_cursor_seen_=false;
    void invalidate_workstation_inputs();
    void book_edit_observed(size_t slot);
    void book_edit_clear();
    void book_edit_tick();
    bool book_edit_pending_=false,book_edit_timed_out_=false;size_t book_edit_slot_=SIZE_MAX;unsigned book_edit_ticks_=0;
    bool glide_requested_=false;unsigned glide_request_ticks_=0;
    bool lectern_take_pending_=false,lectern_page_pending_=false;unsigned lectern_take_ticks_=0,lectern_page_ticks_=0;uint32_t lectern_book_revision_=0;
    void clear_predictions(){slot_predictions_.fill(false);cursor_prediction_=false;craft_result_known_=false;}
    bool prepare_craft_take(GameplayEvent&)const;
    bool send(GameplayEvent&);
    bool send_sequence(GameplayEvent&);
    bool confirm();
    void simulate(const Input&,const WorldQuery&);
    void advance_entities(double seconds);
};
}
