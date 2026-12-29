#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace mc {
struct Vec3 { double x=0, y=0, z=0; };
struct BlockPos { int32_t x=0,y=0,z=0; };
enum class Face : uint8_t { down=0, up=1, north=2, south=3, west=4, east=5 };
struct Box { double min_x=0,min_y=0,min_z=0,max_x=1,max_y=1,max_z=1; };
struct BlockCell {
    uint32_t state=0; bool loaded=false, solid=false, selectable=false;
    // Water only when verified by the state registry; 0 means dry/unknown.
    float water_height=0, slipperiness=.6f;
    bool climbable=false;
};
struct WorldQuery {
    void* context=nullptr;
    BlockCell (*block)(void*,int32_t,int32_t,int32_t)=nullptr;
    // Return number of local collision boxes written (0..capacity); missing callback => cube for solid.
    size_t (*shapes)(void*,uint32_t,Box*,size_t capacity)=nullptr;
    // Optional distinct selection outline; otherwise use collision boxes or a cube.
    size_t (*selection)(void*,uint32_t,Box*,size_t capacity)=nullptr;
};
struct PlayerState {
    Vec3 position{}, velocity{};
    float yaw=0, pitch=0;  // Minecraft degrees: yaw=0 faces +Z; pitch>0 looks down.
    bool on_ground=false, horizontal_collision=false, crouching=false, in_water=false, climbing=false;
};
struct Input {
    float forward=0, strafe=0;  // forward >0; strafe >0 moves right
    float yaw_delta=0, pitch_delta=0;  // accumulated degrees for this update
    bool jump=false, sprint=false, sneak=false;
};
struct BlockHit { bool hit=false; BlockPos block{}; Face face=Face::up; Vec3 point{}; uint32_t state=0; bool inside=false; };
struct ItemStack {
    uint32_t item=0; int32_t count=0;
    bool complete=true; // false when components unsupported or unknown, no speculative item actions
};
struct EntityState {
    int32_t id=0; uint32_t type=0; Vec3 position{}; float yaw=0,pitch=0;
    // Render-only interpolation; authoritative position above remains unchanged.
    Vec3 visual_position{};
    float visual_yaw=0,visual_pitch=0;
    double visual_remaining=0;
};
enum class EventKind : uint8_t {
    movement, teleport_confirm, select_slot, dig_start, dig_cancel, dig_finish, use_block,
    swing, attack_entity, chat, click_slot, close_container, punch
};
struct GameplayEvent {
    EventKind kind=EventKind::movement;
    PlayerState player{};
    Input input{};  // normalized local intent for protocol player-input packets
    BlockHit hit{};
    int32_t value=0, sequence=0, container=0, state=0, slot=0, button=0, mode=0;
    ItemStack slot_item{}, carried{}; // pre-click authoritative stacks
    std::string text{}; // passed to protocol/signing layer; not a fabricated signed chat packet
};
using GameplayEmit = bool (*)(void*, const GameplayEvent&);

class Gameplay {
public:
    static constexpr size_t max_entities=256, max_slots=256, max_chat=16;
    static constexpr double tick_seconds=0.05;
    void set_emitter(GameplayEmit emit,void* context=nullptr);
    void reset();
    // Absolute spawn for neutral fixtures or server state's initial location.
    bool spawn(Vec3 pos,float yaw=0,float pitch=0);
    // Relative position/rotation low 5 flags. Protocol must resolve unsupported velocity flags first.
    bool server_teleport(int32_t id,Vec3 pos,float yaw,float pitch,uint8_t relative_mask=0);
    // Fixed-step simulation; input look consumed once per call, >250ms backlog clipped.
    // Returns simulated ticks, authoritative server teleports never blocked by local collision.
    unsigned update(double seconds,const Input&, const WorldQuery&);
    const PlayerState& player() const { return player_; }
    bool ready() const { return ready_; }
    double eye_y() const { return player_.position.y+(player_.crouching?1.27:1.62); }
    Vec3 direction() const;
    BlockHit target(const WorldQuery&,double reach=4.5) const;
    bool select_slot(int32_t slot);
    bool server_held_slot(int32_t slot);
    int32_t selected_slot() const { return selected_; }
    bool dig(EventKind action,const BlockHit&);
    bool use_block(const BlockHit&);
    // Cumulative sequence receipt, not a successful block mutation. World data is authoritative.
    bool server_block_ack(int32_t sequence);
    int32_t block_sequence() const { return next_sequence_; }
    int32_t acknowledged_block_sequence() const { return block_ack_; }
    size_t pending_block_actions() const { return size_t(next_sequence_-block_ack_); }
    bool swing(int32_t hand=0);
    bool punch(); // explicit user attack intent, no named entity
    bool attack_entity(int32_t id,double reach=3.0);
    bool send_chat(const std::string&);
    bool receive_chat(const std::string&);
    const std::vector<std::string>& chat_history() const { return chat_; }
    // Server snapshots are authoritative. No speculative inventory mutation.
    bool open_container(int32_t id,int32_t state,size_t slots);
    bool container_snapshot(int32_t id,int32_t state,const ItemStack* slots,size_t n,ItemStack cursor={});
    bool container_slot(int32_t id,int32_t state,size_t slot,ItemStack stack);
    bool request_click(int32_t slot,int32_t button,int32_t mode);
    bool server_cursor(ItemStack item);
    bool invalidate_container(int32_t id);
    bool request_close_container();
    bool server_close_container(int32_t id);
    bool container_known()const { return container_known_; }
    int32_t container_id() const { return container_id_; }
    int32_t container_state() const { return container_state_; }
    size_t slot_count() const { return slot_count_; }
    const ItemStack* slots() const { return slots_.data(); }
    const ItemStack& cursor()const { return cursor_; }
    // Read-only independent player inventory cache for HUD while another menu is active.
    // Does not authorize clicks until an active authoritative window exists.
    bool player_inventory_known() const { return player_inventory_known_; }
    const std::array<ItemStack,46>& player_inventory() const { return player_inventory_; }
    bool player_inventory_snapshot(int32_t state,const ItemStack*,size_t);
    bool player_inventory_slot(int32_t state,size_t,ItemStack);
    void invalidate_player_inventory(){player_inventory_known_=false;}
    bool upsert_entity(const EntityState&,bool snap=false);
    bool move_entity(int32_t id,Vec3 delta);
    bool remove_entity(int32_t id);
    const std::vector<EntityState>& entities() const { return entities_; }
private:
    PlayerState player_{};
    bool ready_=false, confirm_pending_=false;
    int32_t confirm_id_=0, selected_=0, next_sequence_=0, block_ack_=0;
    double remainder_=0;
    GameplayEmit emit_=nullptr; void* emit_context_=nullptr;
    std::vector<EntityState> entities_{};
    std::vector<std::string> chat_{};
    std::array<ItemStack,max_slots> slots_{};
    ItemStack cursor_{};
    std::array<ItemStack,46> player_inventory_{};
    int32_t player_inventory_state_=0;
    bool player_inventory_known_=false;
    int32_t container_id_=-1, container_state_=0;
    size_t slot_count_=0;
    bool container_known_=false, click_pending_=false, click_slot_seen_=false, click_cursor_seen_=false;
    bool send(GameplayEvent&);
    bool send_sequence(GameplayEvent&);
    bool confirm();
    void simulate(const Input&,const WorldQuery&);
    void advance_entities(double seconds);
};
}
