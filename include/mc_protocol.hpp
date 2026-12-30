#pragma once
#include "wire.hpp"
#ifdef VOXELLINK_TRANSPORT_CRYPTO
#include "mc_crypto779.hpp"
#endif
#include <array>
#include <functional>
#include <limits>
#include <vector>
namespace mc {
constexpr uint32_t protocol_version = 779;
enum class State { idle, status, status_done, login, config, play, failed, closed };
namespace p779 {
constexpr uint32_t client_chunk=47, client_join=51, client_teleport=74, client_block_update=9, client_custom_payload=25;
constexpr uint32_t server_teleport=0, server_move=31, server_loaded=44, server_custom_payload=22;
}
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
    bool send_teleport_confirm(uint32_t id);
    bool send_player_loaded();
    bool send_player_input(bool forward,bool backward,bool left,bool right,bool jump,bool sneak,bool sprint);
    void close();
    std::function<void(State,uint32_t,const Bytes&)> on_packet;
    std::function<void(int32_t,int32_t,int32_t,const uint32_t*,size_t)> on_section;
    std::function<void(int32_t,int32_t)> on_forget;
    std::function<void(int32_t,int32_t,size_t)> on_column;
    std::function<void(int32_t,int32_t,int32_t,uint32_t)> on_block;
    std::function<void(bool)> on_world_reset;
    std::function<void(const std::string&,const std::vector<std::string>&)> on_registry;
    std::function<bool(const std::string&,const std::vector<std::string>&)> validate_registry;
    size_t sections_received() const { return sections_received_; }
    unsigned advertised_radius()const{return advertised_radius_;}
    bool set_chunk_batch_rate(float chunks_per_tick);
    unsigned sections_per_column()const{return unsigned(active_dimension_.height/16); }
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
