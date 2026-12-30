#pragma once
#include "wire.hpp"
#include "section_lighting.hpp"
#ifdef VOXELLINK_TRANSPORT_CRYPTO
#include "mc_crypto779.hpp"
#endif
#include <array>
#include <functional>
#include <limits>
#include <map>
#include <vector>
namespace mc {
constexpr uint32_t protocol_version = 779;
enum class State { idle, status, status_done, login, config, play, failed, closed };
namespace p779 {
constexpr uint32_t client_chunk=47, client_join=51, client_teleport=74, client_block_update=9, client_custom_payload=25;
constexpr uint32_t server_teleport=0, server_move=31, server_loaded=44, server_custom_payload=22;
}
// Observed Vanilla 779 world metadata, distinct from gameplay input state.
struct WorldClock779 {uint32_t id=0;int64_t ticks=0;float partial_tick=0,rate=0;};
struct WorldBorder779 {
    bool center_known=false,size_known=false,limits_known=false,warning_blocks_known=false,warning_time_known=false;
    double x=0,z=0,old_size=0,new_size=0;
    uint64_t lerp_ms=0;
    uint32_t absolute_max=0,warning_blocks=0,warning_seconds=0;
};
struct WorldMetadata779 {
    bool game_mode_known=false,difficulty_known=false,difficulty_locked=false,raining_known=false,raining=false,rain_known=false,thunder_known=false;
    uint8_t game_mode=0,difficulty=0;
    float rain_level=0,thunder_level=0;
    bool center_known=false,simulation_known=false,spawn_known=false,time_known=false;
    int32_t center_x=0,center_z=0,spawn_x=0,spawn_y=0,spawn_z=0;
    uint32_t simulation_distance=0;
    std::string spawn_dimension;
    float spawn_yaw=0,spawn_pitch=0;
    int64_t game_time=0;
    std::vector<WorldClock779> clock_updates;
    WorldBorder779 border;
};
// Wire-validated block entity metadata. Empty tag means absent or omitted;
// tag_retained distinguishes an intentionally omitted oversized payload.
using RegistryTags779=std::map<std::string,std::map<std::string,std::vector<uint32_t>>>;
struct BlockEntity779 {
    int32_t x=0,y=0,z=0;
    uint32_t type=0;
    Bytes tag;
    bool tag_retained=true;
};
// Callback references are valid only during the call. Callbacks run synchronously in feed().
// Section coordinates are chunk X/Z and section Y; states are indexed y,z,x.
class Protocol {
public:
    bool begin_status(const std::string&, uint16_t);
    // Local, explicitly selected test fixture only. No account impersonation or online auth bypass.
    bool begin_local_login(const std::string&, uint16_t, const std::string&, const std::array<uint8_t,16>&);
    bool begin_fixture_login(const Protocol& verified_status);
    bool verified_fixture() const;
    bool feed(const uint8_t*,size_t);
    bool feed_bounded(const uint8_t*,size_t,size_t packet_budget,size_t& processed,bool yield_after_chunk=false);
    size_t pending_receive_bytes() const { return rx_.size(); }
    Bytes take_outbound();
    State state() const { return phase_; }
    const std::string& error() const { return error_; }
    const std::string& status_response() const { return status_; }
    bool send_play_packet(uint32_t,const Bytes&);
    bool send_move(double x,double y,double z,float yaw,float pitch,bool grounded,bool horizontal_collision);
    bool send_teleport_confirm(uint32_t id,double x,double y,double z,float yaw,float pitch);
    bool send_player_loaded();
    bool send_tick_end();
    bool send_player_input(bool forward,bool backward,bool left,bool right,bool jump,bool sneak,bool sprint);
    void close();
    std::function<void(State,uint32_t,const Bytes&)> on_packet;
    std::function<void(int32_t,int32_t,int32_t,const uint32_t*,size_t)> on_section;
    std::function<void(SectionPos,const SectionBiomes&)> on_biomes;
    std::function<void(int32_t,int32_t,int32_t,const std::vector<SectionLightPatch>&)> on_light;
    std::function<void(int32_t,int32_t)> on_forget;
    std::function<void(int32_t,int32_t,size_t)> on_column;
    std::function<void(int32_t,int32_t,int32_t,uint32_t)> on_block;
    std::function<void(int32_t,int32_t,const std::vector<BlockEntity779>&,bool)> on_block_entities;
    std::function<void(const BlockEntity779&)> on_block_entity;
    std::function<void(bool)> on_world_reset;
    // Authoritative respawn; keep bit0 attribute modifiers, bit1 entity data.
    // Complete world ownership must still be retired, then wait for teleport.
    std::function<void(uint8_t)> on_respawn;
    std::function<void(const std::string&,const std::vector<std::string>&)> on_registry;
    std::function<bool(const std::string&,const std::vector<std::string>&)> validate_registry;
    size_t sections_received() const { return sections_received_; }
    unsigned advertised_radius()const{return advertised_radius_;}
    bool set_chunk_batch_rate(float chunks_per_tick);
    unsigned sections_per_column()const{return unsigned(active_dimension_.height/16); }
    int32_t min_section_y()const{return active_dimension_.min_y/16;}
    int32_t max_section_y_exclusive()const{return (active_dimension_.min_y+active_dimension_.height)/16;}
    bool dimension_joined()const{return joined_;}
    const std::string& dimension_name()const{return dimension_name_;}
    const WorldMetadata779& world_metadata()const{return world_metadata_;}
    const RegistryTags779& registry_tags()const{return registry_tags_;}
    const std::vector<std::string>& enabled_features()const{return enabled_features_;}
    uint64_t tags_revision()const{return tags_revision_;}
    size_t optional_packs_declined()const{return optional_packs_declined_;}
    bool required_pack_unsupported()const{return required_pack_unsupported_;}
    size_t light_updates() const {return light_updates_;}
private:
    friend class SocketSession;
    bool begin_fixture_wire(const std::string&,uint16_t,const std::string&,const std::array<uint8_t,16>&);
    std::string endpoint_host_;
    uint16_t endpoint_port_=0;
    bool fixture_session_=false;
    std::string fixture_username_;
    std::array<uint8_t,16> fixture_uuid_{};
    struct Dimension { int32_t min_y=0,height=0; };
    State phase_=State::idle;
    std::string error_,status_;
    Bytes rx_,tx_;
    int threshold_=-1,pending_threshold_=-1;
    std::vector<Dimension> dimensions_;
    Dimension active_dimension_{};
    std::string dimension_name_;
    WorldMetadata779 world_metadata_;
    size_t world_clock_count_=0;
    RegistryTags779 registry_tags_;
    std::vector<std::string> enabled_features_;
    uint64_t tags_revision_=0;
    size_t optional_packs_declined_=0;
    bool required_pack_unsupported_=false;
    bool joined_=false;
    unsigned advertised_radius_=0;
    float chunk_batch_rate_=4.0f;
#ifdef VOXELLINK_TRANSPORT_CRYPTO
    Crypto779 crypto_;
    bool encrypted_=false;

#endif
    size_t sections_received_=0,light_updates_=0;
    bool queue(uint32_t,const Bytes&);
    bool fail(const char*);
    bool handle(uint32_t,const Bytes&);
    bool apply_options(uint8_t);
    bool config_hello();
    bool decode_registry(const Bytes&);
    bool decode_join(const Bytes&);
    bool decode_respawn(const Bytes&);
    bool decode_updates(uint32_t,const Bytes&);
    bool decode_chunk(const Bytes&);
    bool decode_light_update(const Bytes&);
    bool decode_biome_update(const Bytes&);
    bool decode_world_metadata(uint32_t,const Bytes&);
    bool decode_tags(const Bytes&);
    bool decode_features(const Bytes&);
    bool resource_pack(uint32_t,const Bytes&);
    bool decode_block_entity_update(const Bytes&);
};
// Socket ownership only. On 3DS caller has initialized and owns SOC.
// connect() performs bounded TCP connect after host resolution (OS DNS timeout).
// Only loopback endpoints are accepted by connect_local(); public status requires explicit host.
class SocketSession {
public:
    SocketSession()=default;
    ~SocketSession();
    SocketSession(const SocketSession&)=delete;
    SocketSession& operator=(const SocketSession&)=delete;
    bool connect(const std::string&,uint16_t,int timeout_ms=3000);
    bool connect_local(uint16_t,int timeout_ms=3000);
    bool connect_fixture(const Protocol& verified_status,int timeout_ms=3000);
    bool pump(Protocol&);
    void close();
    bool active() const {return fd_>=0;}
    size_t received_bytes()const{return received_;}
    size_t sent_bytes()const{return sent_bytes_;}
    size_t queued_send_bytes()const{return pending_.size()-sent_;}
    const std::string& error() const {return error_;}
private:
    int fd_=-1;
    bool local_transport_=false;
    std::string fixture_host_;
    uint16_t fixture_port_=0;
    Bytes pending_;
    size_t sent_=0,received_=0,sent_bytes_=0;
    std::string error_;
};
}
