#pragma once
#include "version_mapping.hpp"
#include "mc_versions.hpp"
#include "wire.hpp"
#include "online_join779.hpp"
#include <atomic>
#include <memory>
#include <chrono>
#include "section_lighting.hpp"
#include "resource_pack_stack.hpp"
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
    bool online_mode=false,secure_chat=false;
    bool local_entity_known=false,ticking_known=false,tick_steps_known=false,immediate_respawn_known=false,immediate_respawn=false,limited_crafting_known=false,limited_crafting=false;
    int32_t local_entity_id=0;
    float tick_rate=0;
    bool frozen=false;
    uint32_t tick_steps=0;
    std::map<std::string,std::string> game_rules;
    float rain_level=0,thunder_level=0;
    bool center_known=false,simulation_known=false,spawn_known=false,time_known=false;
    int32_t center_x=0,center_z=0,spawn_x=0,spawn_y=0,spawn_z=0;
    uint32_t simulation_distance=0;
    std::string spawn_dimension;
    float spawn_yaw=0,spawn_pitch=0;
    bool last_death_known=false;std::string last_death_dimension;int32_t last_death_x=0,last_death_y=0,last_death_z=0;
    int64_t game_time=0;
    bool legacy_day_time_known=false,legacy_tick_day_time=false;int64_t legacy_day_time=0;
    std::vector<WorldClock779> clock_updates;
    WorldBorder779 border;
};
// Wire-validated block entity metadata. Empty tag means absent or omitted;
// tag_retained distinguishes an intentionally omitted oversized payload.
using RegistryTags779=std::map<std::string,std::map<std::string,std::vector<uint32_t>>>;
// Shared canonical terrain section decoding, also used by the normal
// chunk stream. Legacy 777 biome cells are expanded from the received 4^3
// samples; no fabricated terrain or inferred registry ordinal.
bool decode_version_section(uint32_t wire_protocol,const Bytes&,size_t& offset,std::vector<uint32_t>&,SectionBiomes&);
struct ConductOffer779{uint64_t revision=0;std::string text;};
struct ClientPreferences779 {
    std::string locale="en_us";uint8_t view_distance=8,chat_visibility=0,skin_parts=0x7f,main_hand=1,particles=2;
    bool chat_colors=true,text_filtering=true,allows_listing=false;
};
bool encode_client_information779(const ClientPreferences779&,Bytes&);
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
    bool begin_status(const std::string&, uint16_t,bool ping=false);
    // Local, explicitly selected test fixture only. No account impersonation or online auth bypass.
    bool begin_local_login(const std::string&, uint16_t, const std::string&, const std::array<uint8_t,16>&);
    bool begin_fixture_login(const Protocol& verified_status);
    // Explicit normal user login; provider must supply an owned profile and
    // verify its exact epoch throughout. Provider outlives this session.
    bool begin_online_login(const std::string&,uint16_t,OnlineJoin779&,bool locally_pressed,uint32_t protocol=protocol_version);
    bool poll_online_join();
    bool online_session()const{return bool(online_);}
    bool waiting_online_join()const{return online_&&online_->ticket!=0;}
    bool online_authorized()const{return online_&&online_->authorized;}
    bool verified_fixture() const;
    bool feed(const uint8_t*,size_t);
    bool feed_bounded(const uint8_t*,size_t,size_t packet_budget,size_t& processed,bool yield_after_chunk=false);
    size_t pending_receive_bytes() const { return rx_.size(); }
    Bytes take_outbound();
    State state() const { return phase_; }
    const std::string& error() const { return error_; }
    const std::string& status_response() const { return status_; }
    bool server_status(ServerStatus& out)const{return !status_.empty()&&parse_server_status(status_,out);}
    int status_latency_ms()const{return status_latency_ms_;}
    bool finish_status_timeout();
    bool status_endpoint_matches(const std::string& host,uint16_t port)const{return phase_==State::status_done&&endpoint_host_==host&&endpoint_port_==port;}
    uint32_t selected_protocol()const{return wire_protocol_;}
    RegistryMappingView registry_mapping()const{auto out=registry_mapping_;out.protocol=wire_protocol_;return out;}
    bool require_native_registry_mapping();
    bool install_registry_mapping(RegistryMappingView view);
    bool status_protocol_matches()const; // Advertised wire protocol only. Proxies may label a range.
    bool send_play_packet(uint32_t,const Bytes&);
    bool send_custom_payload(State,const std::string&,const Bytes&);
    bool send_signed_chat(const std::string&,uint64_t);
    bool send_signed_command(const std::string&,const std::string&,const std::string&,uint64_t);
    const std::vector<Bytes>& chat_roots()const { static const std::vector<Bytes> empty;return online_?online_->certificate.player_certificate_roots:empty; }
    bool signed_chat_ready()const{return online_&&online_->certificate_sent&&!online_->chat_ticket&&!online_->chat_invalid;}
    void acknowledge_chat(const ChatSignature779&,bool visible);
    bool chat_signature_pending()const{return online_&&online_->chat_ticket;}
    std::string take_chat_status();
    bool send_rotation(float yaw,float pitch,bool grounded,bool horizontal_collision);
    bool send_move(double x,double y,double z,float yaw,float pitch,bool grounded,bool horizontal_collision);
    bool send_teleport_confirm(uint32_t id,double x,double y,double z,float yaw,float pitch);
    bool send_player_loaded();
    bool set_client_preferences(const ClientPreferences779&);
    const ConductOffer779& pending_conduct()const{return conduct_;}
    bool accept_conduct(uint64_t revision);
    bool send_tick_end();
    bool send_player_input(bool forward,bool backward,bool left,bool right,bool jump,bool sneak,bool sprint,bool riding=false);
    void close();
    std::function<void(State,uint32_t,const Bytes&)> on_packet;
    std::function<bool()> validate_configuration_complete;
    std::function<void(const RegistryTags779&)> on_tags;
    std::function<bool(const std::string&,uint16_t)> on_transfer; // explicit approval by application, never auto-connect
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
    std::function<void(const std::vector<std::pair<uint32_t,Bytes>>&)> on_dialog_registry;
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
    // Explicit owner review opt-in for this connection. No accept/apply path
    // exposed until native catalog activation has been independently wired.
    bool enable_pack_review(uint64_t generation);
    std::vector<PackState> pending_packs()const;
    const std::vector<PackState>& pack_states()const{return pack_stack_.entries();}
    bool decline_pack(const PackTicket&);
    bool accept_pack(const PackTicket&);
    bool downloaded_pack(const PackTicket&,const LocalResourcePack&);
    bool applied_pack(const PackTicket&,const std::string&,uint64_t);
    bool failed_pack(const PackTicket&,PackResponse779);
    size_t optional_packs_declined()const{return optional_packs_declined_;}
    bool required_pack_unsupported()const{return required_pack_unsupported_;}
    size_t light_updates() const {return light_updates_;}
private:
    friend class SocketSession;
    bool begin_fixture_wire(const std::string&,uint16_t,const std::string&,const std::array<uint8_t,16>&);
    bool begin_login_wire(const std::string&,uint16_t,const std::string&,const std::array<uint8_t,16>&);
    struct OnlineAttempt {
        OnlineJoin779* provider=nullptr;
        AuthProfile profile{};
        uint64_t epoch=0,ticket=0;
        bool authorized=false;
        Bytes response;
        OnlineChatCertificate779 certificate;
        bool certificate_known=false,certificate_sent=false;
        uint64_t chat_ticket=0;
        uint32_t chat_index=0,seen_offset=0,pending_offset=0;
        std::array<ChatSignature779,20> seen{};
        std::array<bool,20> visible{};
        size_t seen_tail=0;
        ChatSignature779 last_signature{};
        bool have_last=false,chat_invalid=false;
        ChatSignRequest779 chat_request;
        std::string chat_command,chat_argument;
        std::array<uint8_t,3> pending_bits{};
        uint8_t pending_checksum=1;
        std::chrono::steady_clock::time_point chat_deadline{};
        std::string chat_status;
        std::chrono::steady_clock::time_point deadline{};
        ~OnlineAttempt(){if(provider&&ticket)provider->cancel_session_join(ticket);if(provider&&chat_ticket)provider->cancel_chat_signature(chat_ticket);}
    };
    bool begin_chat_sign(const std::string&,uint64_t,const std::string&,const std::string&);
    std::unique_ptr<OnlineAttempt> online_;
    std::string endpoint_host_;
    uint16_t endpoint_port_=0;
    bool fixture_session_=false;
    std::string fixture_username_;
    std::array<uint8_t,16> fixture_uuid_{};
    struct Dimension { int32_t min_y=0,height=0; };
    State phase_=State::idle;
    RegistryMappingView registry_mapping_{};bool require_native_remap_=false;std::vector<Bytes> deferred_tags_;size_t deferred_tag_bytes_=0;uint32_t wire_protocol_=protocol_version;bool legacy_sneak_=false,legacy_sprint_=false;
    ClientPreferences779 preferences_{};
    ConductOffer779 conduct_{};uint64_t conduct_revision_=0;
    std::string error_,status_;
    bool status_ping_=false,status_wait_pong_=false;
    uint64_t status_nonce_=0;
    int status_latency_ms_=-1;
    std::chrono::steady_clock::time_point status_started_{},status_ping_started_{};
    Bytes rx_,tx_;
    int threshold_=-1,pending_threshold_=-1;
    std::vector<Dimension> dimensions_;
    Dimension active_dimension_{};
    std::string dimension_name_;
    WorldMetadata779 world_metadata_;
    size_t world_clock_count_=0;
    RegistryTags779 registry_tags_;
    std::map<std::string,Bytes> session_cookies_;size_t session_cookie_bytes_=0;
    std::vector<std::string> enabled_features_;
    uint64_t tags_revision_=0;
    ResourcePackStack pack_stack_;
    uint64_t pack_generation_=0;
    bool pack_review_=false,config_finish_pending_=false;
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
    bool cookie_request(const Bytes&,uint32_t response_id);
    bool store_cookie(const Bytes&);
    bool transfer_offer(const Bytes&);
    bool offer_conduct(const Bytes&);
    void retire_cookies();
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
    bool decline_pending_packs();
    bool finish_pack_configuration();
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
    bool connect(const std::string&,uint16_t,int timeout_ms=3000,const std::atomic<bool>* cancel=nullptr);
    bool adopt_connected(SocketSession& source,const std::string& expected_host,uint16_t expected_port);
    bool activate_online(Protocol&);
    bool connect_local(uint16_t,int timeout_ms=3000);
    bool connect_fixture(const Protocol& verified_status,int timeout_ms=3000);
    bool connect_online(Protocol&,int timeout_ms=3000,const std::string& tcp_host={},uint16_t tcp_port=0);
    bool pump(Protocol&);
    void close();
    bool active() const {return fd_>=0;}
    size_t received_bytes()const{return received_;}
    size_t sent_bytes()const{return sent_bytes_;}
    size_t queued_send_bytes()const{return pending_.size()-sent_;}
    const std::string& error() const {return error_;}
private:
    int fd_=-1;
    bool local_transport_=false,online_transport_=false;
    std::string fixture_host_;
    std::string dialed_host_;uint16_t dialed_port_=0;
    uint16_t fixture_port_=0;
    Bytes pending_;
    size_t sent_=0,received_=0,sent_bytes_=0;
    State online_phase_=State::idle;
    bool online_pack_pending_=false;
    uint64_t online_pack_revision_=0;
    uint64_t online_conduct_revision_=0;
    std::chrono::steady_clock::time_point online_phase_start_{},online_last_receive_{};
    std::string error_;
};
}
