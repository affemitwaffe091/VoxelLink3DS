#pragma once
#include "app_endpoint.hpp"
#include "gameplay.hpp"
#include "gameplay_wire.hpp"
#include "mc_protocol.hpp"
#include "mods.hpp"
#include "world.hpp"
#include <set>
#include <utility>
namespace mc {
struct StreamCoverage {
    size_t expected_columns=0,loaded_columns=0,missing_columns=0,outside_columns=0,total_columns=0;
    size_t expected_sections=0,loaded_sections=0,columns_received=0,columns_retired=0,peak_columns=0;
    unsigned advertised_radius=0,sections_per_column=0;
};
// Single session owner. Transport callbacks, world and gameplay update on caller's thread.
class ClientSession {
public:
    ClientSession()=default;
    ~ClientSession(){close();}
    ClientSession(const ClientSession&)=delete;
    ClientSession& operator=(const ClientSession&)=delete;
    bool begin_status(const Endpoint&,int timeout_ms=3000);
    // Controlled loopback test only. The server has no ownership gate; never a public login path.
    bool verified_fixture() const {return protocol_.verified_fixture();}
    bool begin_fixture(World&,Gameplay&,ModRegistry&);
    bool pump();
    void close();
    State state() const {return protocol_.state();}
    bool active() const {return socket_.active();}
    const std::string& error() const {return error_;}
    const std::string& status_response() const {return protocol_.status_response();}
    const PlayerVitals& gameplay_vitals()const{return gameplay_wire_.vitals();}
    size_t sections_received() const {return protocol_.sections_received();}
    size_t light_updates() const {return protocol_.light_updates();}
    size_t received_bytes()const{return socket_.received_bytes();}
    size_t sent_bytes()const{return socket_.sent_bytes();}
    size_t queued_receive_bytes()const{return protocol_.pending_receive_bytes();}
    size_t queued_send_bytes()const{return socket_.queued_send_bytes();}
    // Full authoritative columns only, independent of visible/meshed radius. Radius > 8 returns zero expected.
    StreamCoverage stream_coverage(int32_t center_x,int32_t center_z,unsigned radius)const;
    // Optional bounded flow-control hint. Never changes the requested coverage radius.
    bool set_chunk_batch_rate(float chunks_per_tick){return protocol_.set_chunk_batch_rate(chunks_per_tick); }
    // Called after the controlled fixture's data is actually ready in the engine.
    bool fixture_ready();
    std::function<void(SectionPos)> section_changed;
    // Optional precise callback for actual block value changes. If unset, section_changed is used.
    std::function<void(int32_t,int32_t,int32_t)> block_changed;
    size_t unchanged_sections()const{return unchanged_sections_;}
    size_t unchanged_blocks()const{return unchanged_blocks_;}
private:
    Protocol protocol_;
    SocketSession socket_;
    GameplayWire779 gameplay_wire_;
    World* world_=nullptr;
    Gameplay* game_=nullptr;
    ModRegistry* registries_=nullptr;
    std::string error_;
    std::set<std::pair<int32_t,int32_t>> columns_;
    size_t columns_received_=0,columns_retired_=0,peak_columns_=0;
    size_t unchanged_sections_=0,unchanged_blocks_=0;
    bool callback_failed_=false, fixture_mode_=false, ready_sent_=false;
    void fail_callback(const char*);
    static bool emit(void*,const GameplayEvent&);
    bool event(const GameplayEvent&);
    void packet(State,uint32_t,const Bytes&);
};
}
