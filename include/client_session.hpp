#pragma once
#include "fabric_session_767.hpp"
#include "sign_editor_779.hpp"
#include "server_links_779.hpp"
#include "server_dialog_779.hpp"
#include "map_data_779.hpp"
#include "app_endpoint.hpp"
#include "gameplay.hpp"
#include "gameplay_wire.hpp"
#include "mc_protocol.hpp"
#include "sound_events.hpp"
#include "mods.hpp"
#include "native_extension_session.hpp"
#include "world.hpp"
#include <set>
#include <utility>
#include <tuple>
namespace mc {
class ConnectionDialJob;
struct PendingConductOffer{uint64_t revision=0,connection_generation=0;std::string text;};
struct PendingBookRead779{uint64_t revision=0,connection_generation=0,world_generation=0;uint8_t hand=0;std::shared_ptr<const BookContent> book;};
struct PendingSignEdit779{SignEditPosition779 target;uint64_t revision=0,connection_generation=0,world_generation=0;bool editable=false;std::array<std::string,4> lines{};};
struct ServerTransferOffer{Endpoint destination;uint64_t connection_generation=0;};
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
struct PluginDiagnostics779 {
    std::string brand,last_unsupported_channel;
    std::set<std::string> registered_channels;
    size_t unsupported_payloads=0,rejected_payloads=0;
};
class NativeGameplayFacts;
class NativeModuleRegistry;
struct NativeCompatibilityIdentity;
// Compiled-in owner-thread callbacks. An exact native module must establish
// matching server-side identity (not merely raw registry names), domain
// bindings and required content readiness before registry completion.
struct FabricClientHooks767 {
    void* user=nullptr;
    bool (*install)(void*,const FabricRegistrySync767&,const NativeRegistryRemap767&,uint64_t registry_epoch,uint64_t connection,uint64_t world)=nullptr;
    bool (*world)(void*,uint64_t connection,uint64_t world)=nullptr;
    void (*retire)(void*,uint64_t connection,uint64_t world,bool disconnect)=nullptr;
    void (*tags)(void*,const RegistryTags779&,uint64_t connection,uint64_t world)=nullptr;
    void (*recipes)(void*,const LegacyRecipeCatalog767&,uint64_t connection,uint64_t world)=nullptr;
};
class ClientSession {
public:
    ClientSession()=default;
    ~ClientSession(){close();}
    ClientSession(const ClientSession&)=delete;
    ClientSession& operator=(const ClientSession&)=delete;
    bool begin_status(const Endpoint&,int timeout_ms=3000,bool ping=false);
    bool begin_status_preconnected(const Endpoint&,ConnectionDialJob&,uint64_t generation,bool ping=false);
    // Controlled loopback test only. The server has no ownership gate; never a public login path.
    bool verified_fixture() const {return protocol_.verified_fixture();}
    bool begin_fixture(World&,Gameplay&,ModRegistry&);
    bool begin_online(const Endpoint&,OnlineJoin779&,World&,Gameplay&,ModRegistry&,bool locally_pressed,int timeout_ms=3000,uint32_t requested_protocol=0);
    bool begin_online_preconnected(const Endpoint&,ConnectionDialJob&,uint64_t generation,OnlineJoin779&,World&,Gameplay&,ModRegistry&,bool locally_pressed,uint32_t requested_protocol=0);
    bool configure_fabric_767(NativeGameplayFacts&,const NativeCompatibilityIdentity&,std::string_view expected_source_sha256,
        NativeModuleRegistry&,const std::vector<FabricModuleChannel767>& validated_channels,FabricClientHooks767);
    bool send_fabric_payload_767(uint64_t connection,FabricPhase767,std::string_view module,std::string_view channel,const Bytes&);
    bool fabric_registry_ready()const{return fabric_session_&&fabric_session_->configuration_ready(connection_generation());}
    uint32_t selected_protocol()const{return protocol_.selected_protocol();}
    uint32_t negotiated_protocol()const{return online_mode_&&socket_.active()&&protocol_.online_authorized()&&(protocol_.state()==State::config||protocol_.state()==State::play)?protocol_.selected_protocol():0;}
    bool waiting_online_join()const{return protocol_.waiting_online_join();}
    bool online_authorized()const{return protocol_.online_authorized();}
    bool pump();
    void close();
    State state() const {return protocol_.state();}
    bool active() const {return socket_.active();}
    std::function<ModDispatch(ModPhase,const Bytes&)> mod_payload;
    const PluginDiagnostics779& plugin_diagnostics()const{return plugins_;}
    const ServerLinks779& server_links()const{return server_links_;}
    bool pending_server_dialog(ServerDialog779& out)const;
    bool dismiss_server_dialog(uint64_t revision,uint64_t connection_generation,bool close_button);
    bool set_client_preferences(const ClientPreferences779&);
    bool set_native_server_notices(bool enabled){if(state()==State::login||state()==State::config||state()==State::play)return false;native_notices_enabled_=enabled;return true;}
    std::string native_server_notice()const{return native_extension_.notice(notice_clock_ms()/50);}
    const NativeExtensionDiagnostics& native_extension_diagnostics()const{return native_extension_.diagnostics();}

    bool send_mod_payload(const ChannelRegistry&,ModPhase,const std::string&,const Bytes&,uint64_t connection);
    const std::string& error() const {return error_;}
    const std::string& status_response() const {return protocol_.status_response();}
    bool server_status(ServerStatus& out)const{return protocol_.server_status(out);}
    int status_latency_ms()const{return protocol_.status_latency_ms();}
    bool status_protocol_matches()const{return protocol_.status_protocol_matches();}
    const std::string& container_title()const{return gameplay_wire_.container_title();}
    const ServerNotices& notices()const{return gameplay_wire_.notices();}
    const MultiplayerInfo779& multiplayer_info()const{return gameplay_wire_.multiplayer_info();}
    const PlayerVitals& gameplay_vitals()const{return gameplay_wire_.vitals();}
    const PlayerAbilities779& abilities()const{return gameplay_wire_.abilities();}
    bool default_mining_modifiers_known(bool verified_local)const{return gameplay_wire_.default_mining_modifiers_known(verified_local);}
    MovementTuning observed_movement(bool verified_local)const{const auto& m=protocol_.world_metadata();return gameplay_wire_.observed_movement(verified_local,m.game_mode_known,m.game_mode);}
    bool verified_avatar_bounds(const EntityState& entity,bool verified_local,Box& out)const{return gameplay_wire_.verified_avatar_bounds(entity,verified_local,out);}
    bool verified_avatar_camera_bounds(const EntityState& entity,bool verified_local,Box& out,double& eye)const{return gameplay_wire_.verified_avatar_camera_bounds(entity,verified_local,out,eye);}
    bool verified_entity_bounds(const EntityState& entity,bool verified_local,Box& out)const{return gameplay_wire_.verified_entity_bounds(entity,verified_local,out);}
    const std::vector<int32_t>* passengers(int32_t id)const{return gameplay_wire_.passengers(id);}
    int32_t vehicle_of(int32_t id)const{return gameplay_wire_.vehicle_of(id);}
    int32_t leash_holder(int32_t id)const{return gameplay_wire_.leash_holder(id);}
    const std::map<int32_t,BlockDestruction779>& block_destruction()const{return gameplay_wire_.block_destruction();}
    const EntitySurvival779* survival(int32_t id)const{return gameplay_wire_.survival(id);}
    const EntitySurvival779* local_survival()const{const auto& m=protocol_.world_metadata();return m.local_entity_known?gameplay_wire_.survival(m.local_entity_id):nullptr;}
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
    bool play_ready();
    bool fixture_ready(){return play_ready();}
    // Synthetic verified local fixture only; never provides public signed chat.
    bool send_chat_command(const std::string&,uint64_t captured_connection);
    const std::vector<ChatActionRecord779>& chat_actions()const{return gameplay_wire_.chat_actions();}
    bool execute_chat_action(uint64_t revision,size_t index,bool explicit_confirm,uint64_t captured_connection);
    bool send_signed_chat(const std::string&,uint64_t stamp,uint64_t captured_connection);
    std::string take_chat_status(){return protocol_.take_chat_status();}
    bool signed_chat_ready()const{return protocol_.signed_chat_ready();}
    bool request_suggestions(const std::string&,uint64_t captured_connection);
    const RecipeBookSettings779& recipe_book_settings()const{return gameplay_wire_.recipe_book_settings();}
    bool send_recipe_book_settings(uint8_t type,bool open,bool filtering,uint64_t captured_connection);
    bool mark_recipe_viewed(uint32_t display_id,uint64_t captured_connection);
    bool recipe_viewed_locally(uint32_t display_id)const{return viewed_recipes_.count(display_id)!=0;}
    bool suggestion_ready()const{return suggestions_ready_;}
    const CommandSuggestions779& suggestions()const{return suggestions_;}
    bool complete_suggestion(const std::string&,size_t,std::string&)const;
    bool send_controlled_chat(const std::string&,uint64_t epoch_ms,uint64_t salt,uint64_t captured_connection);
    uint64_t connection_generation()const{return pack_connection_generation_;}
    bool pending_conduct(PendingConductOffer& out)const;
    bool respond_conduct(uint64_t revision,uint64_t generation,bool accept,bool explicit_confirm);
    bool pending_transfer(ServerTransferOffer& out)const;
    bool pending_sign_editor(PendingSignEdit779& out)const;
    bool pending_book_reader(PendingBookRead779& out)const;
    bool close_book_reader(uint64_t revision,uint64_t connection,uint64_t world);
    bool respond_sign_editor(uint64_t revision,uint64_t connection,uint64_t world,bool submit,bool explicit_confirm,const std::array<std::string,4>& lines);
    bool consume_transfer(uint64_t captured_generation,bool explicit_confirm,Endpoint& out);
    bool cancel_transfer(uint64_t captured_generation);
    std::function<void(SectionPos)> section_changed;
    // Source section changed; owner must invalidate matching neighbors too.
    std::function<void(SectionPos)> light_changed;
    std::function<void(const SoundEvent779&)> sound_event;
    // Synchronous optional visual event for currently loaded sections only.
    std::function<void(const BlockEvent779&)> block_event;
    std::function<void(const ParticleEvent779&)> particle_event;
    size_t particle_refusals()const{return particle_refusals_;}
    std::function<void(const StopSound779&)> stop_sound;
    size_t sound_refusals()const{return sound_refusals_;}
    std::function<void(uint32_t,uint32_t,size_t)> inventory_refusal;
    std::function<void(EventKind,uint32_t,bool)> action_sent;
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
    const std::string& death_message()const{return gameplay_wire_.death_message();}
    int32_t server_camera_entity_id()const{return gameplay_wire_.camera_entity_id();}
    const RegistryTags779& registry_tags()const{return protocol_.registry_tags();}
    const std::vector<std::string>& enabled_features()const{return protocol_.enabled_features();}
    uint64_t tags_revision()const{return protocol_.tags_revision();}
    void set_pack_review(bool enable){pack_review_enabled_=enable;}
    std::vector<PackState> pending_packs()const{return protocol_.pending_packs();}
    const std::vector<PackState>& pack_states()const{return protocol_.pack_states();}
    bool decline_pack(const PackTicket& ticket){return protocol_.decline_pack(ticket);}
    bool accept_pack(const PackTicket& ticket){return protocol_.accept_pack(ticket);}
    bool downloaded_pack(const PackTicket& ticket,const LocalResourcePack& pack){return protocol_.downloaded_pack(ticket,pack);}
    bool applied_pack(const PackTicket& ticket,const std::string& digest,uint64_t catalog){return protocol_.applied_pack(ticket,digest,catalog);}
    bool failed_pack(const PackTicket& ticket,PackResponse779 code){return protocol_.failed_pack(ticket,code);}
    size_t optional_packs_declined()const{return protocol_.optional_packs_declined();}
    bool required_pack_unsupported()const{return protocol_.required_pack_unsupported();}
    uint64_t world_generation()const{return world_generation_;}
    const BlockEntityStore779& block_entities()const{return block_entities_;}
    size_t block_entity_refusals()const{return block_entity_refusals_;}
    const MapCache779& maps()const{return maps_;}
    size_t map_refusals()const{return map_refusals_;}
    // Optional precise callback for actual block value changes. If unset, section_changed is used.
    std::function<void(int32_t,int32_t,int32_t)> block_changed;
    size_t unchanged_sections()const{return unchanged_sections_;}
    size_t unchanged_blocks()const{return unchanged_blocks_;}
private:
    Protocol protocol_;
    ServerTransferOffer transfer_;
    PendingSignEdit779 sign_editor_;
    PendingBookRead779 book_reader_;uint64_t book_revision_=0;
    uint64_t sign_revision_=0,sign_deadline_=0;
    uint32_t sign_state_=0,sign_type_=0;Bytes sign_tag_;
    void clear_sign_editor();
    void capture_sign_editor();
    bool sign_editor_current()const;
    ClientPreferences779 preferences_{};
    PluginDiagnostics779 plugins_;
    ServerLinks779 server_links_{};uint64_t server_links_revision_=0;
    ServerDialog779 server_dialog_{};uint64_t server_dialog_revision_=0;
    std::map<uint32_t,ServerDialog779> dialog_registry_;
    NativeExtensionSession native_extension_;
    std::unique_ptr<FabricSession767> fabric_session_;
    std::shared_ptr<void> fabric_owner_;
    FabricClientHooks767 fabric_hooks_{};
    bool send_fabric_reply_767(const FabricReply767&,FabricPhase767);
    void retire_fabric_767(bool disconnect);
    bool native_notices_enabled_=false;
    void plugin_packet(ModPhase,const Bytes&);
    bool pack_review_enabled_=false;uint64_t pack_connection_generation_=0;
    WorldLighting lighting_;
    BlockEntityStore779 block_entities_;
    MapCache779 maps_;size_t map_refusals_=0;
    size_t block_entity_refusals_=0,particle_refusals_=0;
    SocketSession socket_;
    GameplayWire779 gameplay_wire_;
    CommandSuggestions779 suggestions_;
    uint32_t suggestion_id_=0;
    std::string suggestion_input_;
    bool suggestions_ready_=false;
    std::set<uint32_t> viewed_recipes_;
    World* world_=nullptr;
    Gameplay* game_=nullptr;
    ModRegistry* registries_=nullptr;
    std::string error_;
    std::set<std::pair<int32_t,int32_t>> columns_;
    size_t columns_received_=0,columns_retired_=0,peak_columns_=0;
    size_t unchanged_sections_=0,unchanged_blocks_=0,lighting_refusals_=0;
    uint64_t world_generation_=0;
    size_t sound_refusals_=0;
    bool callback_failed_=false, fixture_mode_=false, online_mode_=false, ready_sent_=false;
    bool prepare_status(const Endpoint&,bool ping);
    bool prepare_online(const Endpoint&,OnlineJoin779&,const World&,const ModRegistry&,bool locally_pressed,uint32_t requested_protocol);
    bool attach_gameplay(World&,Gameplay&,ModRegistry&,bool fixture);
    void fail_callback(const char*);
    void bind_banner_queries();
    void retire_world(bool clear_registry);
    static bool emit(void*,const GameplayEvent&);
    bool event(const GameplayEvent&);
    void packet(State,uint32_t,const Bytes&);
};
}
