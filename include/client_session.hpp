#pragma once
#include "app_endpoint.hpp"
#include "gameplay.hpp"
#include "gameplay_wire.hpp"
#include "mc_protocol.hpp"
#include "mods.hpp"
#include "world.hpp"
namespace mc {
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
    size_t sections_received() const {return protocol_.sections_received();}
    size_t light_updates() const {return protocol_.light_updates();}
    size_t received_bytes()const{return socket_.received_bytes();}
    size_t sent_bytes()const{return socket_.sent_bytes();}
    size_t queued_receive_bytes()const{return protocol_.pending_receive_bytes();}
    size_t queued_send_bytes()const{return socket_.queued_send_bytes();}
    // Called after the controlled fixture's data is actually ready in the engine.
    bool fixture_ready();
    std::function<void(SectionPos)> section_changed;
private:
    Protocol protocol_;
    SocketSession socket_;
    GameplayWire779 gameplay_wire_;
    World* world_=nullptr;
    Gameplay* game_=nullptr;
    ModRegistry* registries_=nullptr;
    std::string error_;
    bool callback_failed_=false, fixture_mode_=false, ready_sent_=false;
    void fail_callback(const char*);
    static bool emit(void*,const GameplayEvent&);
    bool event(const GameplayEvent&);
    void packet(State,uint32_t,const Bytes&);
};
}
