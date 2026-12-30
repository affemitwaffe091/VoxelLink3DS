#pragma once
#include "app_endpoint.hpp"
#include "gameplay.hpp"
#include "gameplay_wire.hpp"
#include "mc_protocol.hpp"
#include "mods.hpp"
#include "world.hpp"
#include <set>
#include <utility>
#include <tuple>
namespace mc {
struct StreamCoverage {
    size_t expected_columns=0,loaded_columns=0,missing_columns=0,outside_columns=0,total_columns=0;
    size_t expected_sections=0,loaded_sections=0,columns_received=0,columns_retired=0,peak_columns=0;
    unsigned advertised_radius=0,sections_per_column=0;
};
// Bounded authoritative metadata cache. No interpretation/execution of NBT.
class BlockEntityStore779 {
public:
    using Key=std::tuple<int32_t,int32_t,int32_t>;
    using Records=std::map<Key,BlockEntity779>;
    explicit BlockEntityStore779(size_t max_bytes=2*1024*1024,size_t max_records=4096):max_bytes_(max_bytes),max_records_(max_records){}
    const Records& records()const{return records_;}
    size_t bytes()const{return bytes_;}
    uint64_t revision()const{return revision_;}
    bool replace_column(int32_t,int32_t,const std::vector<BlockEntity779>&,bool complete);
    bool update(const BlockEntity779&);
    void erase(int32_t,int32_t,int32_t);
    void erase_column(int32_t,int32_t);
    void clear();
private:
    size_t max_bytes_,max_records_,bytes_=0;
    uint64_t revision_=0;
    Records records_;
    static size_t charge(const BlockEntity779& e){return sizeof(BlockEntity779)+64+e.tag.size();}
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
    // Source section changed; owner must invalidate matching neighbors too.
    std::function<void(SectionPos)> light_changed;
    const WorldLighting& lighting()const{return lighting_;}
    // Optional verified matching vanilla data only. Install after session identity
    // is established, and keep source immutable until close/reset. Unknown => hold.
    std::function<bool(BlockState,uint8_t&)> block_emission;
    size_t lighting_refusals()const{return lighting_refusals_;}
    int32_t min_section_y()const{return protocol_.min_section_y();}
    int32_t max_section_y_exclusive()const{return protocol_.max_section_y_exclusive();}
    bool dimension_joined()const{return protocol_.dimension_joined();}
    const std::string& dimension_name()const{return protocol_.dimension_name();}
    const WorldMetadata779& world_metadata()const{return protocol_.world_metadata();}
    const RegistryTags779& registry_tags()const{return protocol_.registry_tags();}
    const std::vector<std::string>& enabled_features()const{return protocol_.enabled_features();}
    uint64_t tags_revision()const{return protocol_.tags_revision();}
    size_t optional_packs_declined()const{return protocol_.optional_packs_declined();}
    bool required_pack_unsupported()const{return protocol_.required_pack_unsupported();}
    uint64_t world_generation()const{return world_generation_;}
    const BlockEntityStore779& block_entities()const{return block_entities_;}
    size_t block_entity_refusals()const{return block_entity_refusals_;}
    // Optional precise callback for actual block value changes. If unset, section_changed is used.
    std::function<void(int32_t,int32_t,int32_t)> block_changed;
    size_t unchanged_sections()const{return unchanged_sections_;}
    size_t unchanged_blocks()const{return unchanged_blocks_;}
private:
    Protocol protocol_;
    WorldLighting lighting_;
    BlockEntityStore779 block_entities_;
    size_t block_entity_refusals_=0;
    SocketSession socket_;
    GameplayWire779 gameplay_wire_;
    World* world_=nullptr;
    Gameplay* game_=nullptr;
    ModRegistry* registries_=nullptr;
    std::string error_;
    std::set<std::pair<int32_t,int32_t>> columns_;
    size_t columns_received_=0,columns_retired_=0,peak_columns_=0;
    size_t unchanged_sections_=0,unchanged_blocks_=0,lighting_refusals_=0;
    uint64_t world_generation_=0;
    bool callback_failed_=false, fixture_mode_=false, ready_sent_=false;
    void fail_callback(const char*);
    void retire_world(bool clear_registry);
    static bool emit(void*,const GameplayEvent&);
    bool event(const GameplayEvent&);
    void packet(State,uint32_t,const Bytes&);
};
}
