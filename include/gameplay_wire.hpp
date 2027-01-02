#pragma once
#include "legacy_recipe_wire_767.hpp"
#include "version_mapping.hpp"
#include <set>
#include "auth.hpp"
#include "gameplay.hpp"
#include "server_notices.hpp"
#include "wire.hpp"
#include <map>
namespace mc {
// Factual game packet subset for protocol 779; movement/teleport session control stays in Protocol.
// Returns false on unsupported event; no partial output. Caller sends only while negotiated Play.
bool encode_gameplay779(const GameplayEvent&,uint32_t& packet_id,Bytes& payload,uint32_t wire_protocol=779,RegistryMappingView mapping={});
// Exact unsigned packet encoder for explicitly authorized owner-only local QA
// with independently established empty LastSeen state. Never called by normal
// event dispatcher or used for signed/online chat. Reject commands.
bool player_chat_signature779(const Bytes&,ChatSignature779&,bool&);
bool encode_chat_command779(const std::string&,Bytes&);
// Bounded inert component projection from a larger packet; transactional position.
bool decode_plain_notice779(const Bytes&,size_t& offset,std::string&);
enum class ChatActionKind779{suggest_command,run_command,open_url,copy_text};
struct ChatAction779{ChatActionKind779 kind=ChatActionKind779::suggest_command;std::string value,label;};
struct RecipeBookSettings779{std::array<bool,4> open{},filtering{};bool known=false;};
struct ChatActionRecord779{uint64_t revision=0;std::string message;std::vector<ChatAction779> actions;};
// Observed command tree: safe bounded grammar for the signed message
// argument used by ordinary Vanilla /me, /msg and their redirects.
struct CommandNode779 {
    uint8_t flags=0;uint32_t argument=UINT32_MAX,redirect=UINT32_MAX;
    std::string name;std::vector<uint32_t> children;
};
enum class CommandSignState779{unknown,unsigned_command,signed_argument,unsupported};
struct CommandSignPlan779{CommandSignState779 state=CommandSignState779::unknown;std::string name,value;};
struct CommandTree779 {
    uint32_t root=0;std::vector<CommandNode779> nodes;
    bool decode(const Bytes&,uint32_t wire_protocol=779);
    CommandSignPlan779 plan(std::string_view)const;
};
struct CommandSuggestions779 {uint32_t id=0,start=0,length=0;std::vector<std::string> choices;};
bool encode_suggestion_request779(uint32_t,const std::string&,Bytes&);
bool decode_suggestions779(const Bytes&,CommandSuggestions779&);
bool apply_suggestion779(const std::string&,const CommandSuggestions779&,size_t,std::string&);
bool encode_owner_local_chat779(const std::string&,uint64_t epoch_ms,uint64_t salt,Bytes&);
// Observed event, not a block state mutation. block_type is the block
// registry ordinal, not a global state ID.
struct ParticleOptions779 {
    uint32_t type=0,block_state=0,color=0,color_to=0;
    float scale=1;
    bool block_state_known=false,color_known=false,color_to_known=false,scale_known=false,item_known=false;
    ItemStack item{};
};
struct ParticleEvent779 {
    ParticleOptions779 options;
    Vec3 position{},spread{},speed{};
    uint32_t count=0,randomization=0;
    bool override_limiter=false,always_show=false;
};
bool decode_particle779(const Bytes&,ParticleEvent779&,uint32_t wire_protocol=779,RegistryMappingView mapping={});
struct BlockEvent779 {BlockPos pos;uint8_t action=0,value=0;uint32_t block_type=0;};
bool decode_block_event779(const Bytes&,BlockEvent779&,uint32_t wire_protocol=779,RegistryMappingView mapping={});
enum class GameplayWireResult { handled, ignored, unsupported, malformed, limit };
struct PlayerVitals { float health=0,saturation=0;uint32_t food=0;bool known=false;float experience_progress=0;uint32_t experience_level=0,experience_total=0;bool experience_known=false; };
struct PlayerAbilities779 {bool known=false,invulnerable=false,flying=false,can_fly=false,instabuild=false;float fly_speed=0,walk_speed=0;bool flight_pending=false;};
struct MobEffect779 {uint32_t id=0,amplifier=0;int32_t duration=0;uint8_t flags=0;};
struct DamageNotice779 {bool known=false,has_position=false;uint32_t type=0;int32_t cause=-1,direct=-1;Vec3 position{};};
struct AttributeModifier779 {std::string name;double amount=0;uint8_t operation=0;};
struct Attribute779 {uint32_t id=0;double base=0;std::vector<AttributeModifier779> modifiers;};
struct EntityPose779 {bool flags_known=false,pose_known=false,air_known=false;uint8_t flags=0;uint32_t pose=0;int32_t air=0;};
struct EntityMetaScalar779 {
    uint8_t index=0,serializer=0;
    uint32_t value=0,value2=0,value3=0;
    std::array<float,3> vector{};
    std::array<float,4> quaternion{};
};
struct EntitySurvival779 {EntityPose779 visual;uint8_t item_metadata_index=255;
    std::vector<EntityMetaScalar779> metadata;
    bool spawn_initialized=false,metadata_initialized=false,attributes_initialized=false;
    bool entity_event_known=false;uint8_t entity_event=0;uint64_t entity_event_at=0;
    bool spawn_data_known=false,spawn_block_state_known=false,display_text_known=false,display_text_truncated=false;
    int32_t spawn_data=0;uint32_t spawn_block_state=0;std::string display_text;
    bool metadata_reliable=true; // unknown-length optional update invalidates hitbox/pose authority until respawn
    const EntityMetaScalar779* scalar_metadata(uint8_t index)const{for(const auto& e:metadata)if(e.index==index)return &e;return nullptr;}
bool item_metadata_known=false,custom_name_known=false,custom_name_visible_known=false,custom_name_visible=false;ItemStack item_metadata{};std::string custom_name;bool projectile_power_known=false,hurt_animation_known=false,animation_known=false;double projectile_power=0;float hurt_yaw=0;uint8_t animation=0;uint64_t visual_event_revision=0,hurt_animation_at=0,animation_at=0;std::array<ItemStack,8> equipment{};uint8_t equipment_known=0;std::map<uint32_t,MobEffect779> effects;std::map<uint32_t,Attribute779> attributes;DamageNotice779 damage;};
using PlayerUuid779=std::array<uint8_t,16>;
struct PlayerInfo779 {
    std::string name,display_name,texture_value,texture_signature;
    std::array<uint8_t,16> chat_session{};
    std::vector<uint8_t> chat_key,chat_certificate;
    uint64_t chat_expiry=0;
    uint32_t chat_last_index=0;bool chat_index_known=false;
    int32_t latency=0,list_order=0;uint8_t mode=0;
    bool listed=false,hat=true;
};
struct PlayerAppearance779 {std::string texture_value;bool hat=true;};
struct BossInfo779 {std::string title;float progress=0;uint8_t color=0,style=0,flags=0;};
struct ScoreNumber779 {uint8_t kind=0;std::string fixed;}; // 0 default, 1 blank, 2 styled, 3 fixed
struct ScoreLine779 {int32_t score=0;std::string display;ScoreNumber779 format;};
struct Objective779 {std::string title;uint8_t render_type=0;ScoreNumber779 format;std::map<std::string,ScoreLine779> scores;};
struct TeamInfo779 {
    std::string title,prefix,suffix;
    uint8_t name_tag_visibility=0,collision_rule=0,options=0;
    int16_t color=-1;
    std::set<std::string> members;
};
struct MultiplayerInfo779 {
    std::map<PlayerUuid779,PlayerInfo779> players;
    std::map<PlayerUuid779,PlayerAppearance779> appearances;
    std::map<PlayerUuid779,BossInfo779> bosses;
    std::map<std::string,Objective779> objectives;
    std::map<std::string,TeamInfo779> teams;
    const TeamInfo779* team_for(const std::string& member)const;
    std::string decorate_name(const std::string& member)const;
    std::string sidebar_for(const std::string& viewer)const;
    bool name_tag_visible(const std::string& member,const std::string& viewer)const;
    std::array<std::string,19> displays{};
    std::string tab_header,tab_footer;
    uint64_t revision=0;
    size_t listed()const{size_t count=0;for(auto& entry:players)count+=entry.second.listed;return count;}
    std::string console(unsigned tab,size_t& offset,std::string_view local_member={})const;
};
struct MountCapabilities779{int32_t vehicle=-1;uint8_t kind=0;bool jump=false,inventory=false;};
struct BlockDestruction779{BlockPos pos{};uint8_t stage=0;uint64_t observed_ms=0;};
class GameplayWire779 {
public:
    GameplayWireResult apply(uint32_t packet_id,const Bytes&,Gameplay&,uint64_t now=notice_clock_ms());
    bool set_protocol(uint32_t protocol){if(protocol!=767&&protocol!=774&&protocol!=777&&protocol!=778&&protocol!=779)return false;wire_protocol_=protocol;return true;}
    void set_registry_mapping(RegistryMappingView mapping){registry_mapping_=mapping;}
    const ServerNotices& notices()const{return notices_;}
    bool chat_visible()const{return chat_visible_;}
    CommandSignPlan779 command_sign_plan(std::string_view command)const{return commands_.plan(command);}
    const std::vector<ChatActionRecord779>& chat_actions()const{return chat_actions_;}
    bool received_chat_signature(ChatSignature779& sig)const{if(!chat_signature_present_)return false;sig=chat_signature_;return true;}
    // Trusted authority keys are provisioned only via the authenticated TLS
    // service metadata path. A roster key alone does not establish identity.
    void set_chat_roots(const std::vector<Bytes>& roots){chat_roots_.clear();for(const auto& key:roots)if(chat_roots_.size()<4&&!key.empty()&&key.size()<=1024)chat_roots_.push_back(key);}

    const MultiplayerInfo779& multiplayer_info()const{return multiplayer_info_;}
    void reset(){legacy_recipes_.clear();legacy_unlocked_.clear();registry_mapping_={};pending_container_=-1;pending_type_=0;title_.clear();death_message_.clear();camera_entity_=-1;recipe_settings_={};notices_={};multiplayer_info_={};vitals_={};abilities_={};survival_.clear();block_destruction_.clear();passengers_.clear();leashes_.clear();local_id_=-1;chat_cache_.clear();signed_chat_rows_.clear();last_chat_row_=0;chat_roots_.clear();chat_signature_present_=false;chat_visible_=false;chat_actions_.clear();commands_={};}
    bool reset_dimension(uint8_t keep){if(keep&~uint8_t(3))return false;auto local=local_id_;auto info=std::move(multiplayer_info_);auto cache=std::move(chat_cache_);auto roots=std::move(chat_roots_);auto actions=std::move(chat_actions_);auto signed_rows=std::move(signed_chat_rows_);auto commands=std::move(commands_);auto recipe=recipe_settings_;auto legacy=std::move(legacy_recipes_);auto unlocked=std::move(legacy_unlocked_);reset();legacy_recipes_=std::move(legacy);legacy_unlocked_=std::move(unlocked);recipe_settings_=recipe;chat_actions_=std::move(actions);signed_chat_rows_=std::move(signed_rows);commands_=std::move(commands);multiplayer_info_=std::move(info);chat_cache_=std::move(cache);chat_roots_=std::move(roots);local_id_=local;return true;}
    uint32_t last_slot_component()const{return last_slot_component_;}
    const PlayerVitals& vitals()const{return vitals_;}
    void set_local_entity_id(int32_t id){local_id_=id;}
    const PlayerAbilities779& abilities()const{return abilities_;}
    void project_sent_flight(bool flying){if(abilities_.known&&abilities_.can_fly){abilities_.flying=flying;abilities_.flight_pending=true;}}
    bool default_mining_modifiers_known(bool exact_registry_identity)const;
    MovementTuning observed_movement(bool exact_registry_identity,bool mode_known=false,uint8_t mode=0)const;
    const std::vector<int32_t>* passengers(int32_t vehicle)const{auto it=passengers_.find(vehicle);return it==passengers_.end()?nullptr:&it->second;}
    int32_t vehicle_of(int32_t passenger)const;
    bool vehicle_authorized(const Gameplay&,int32_t vehicle)const;
    MountCapabilities779 mount_capabilities(const Gameplay&)const;
    int32_t leash_holder(int32_t entity)const{auto it=leashes_.find(entity);return it==leashes_.end()?-1:it->second;}
    const EntitySurvival779* survival(int32_t id)const{auto it=survival_.find(id);return it==survival_.end()?nullptr:&it->second;}
    int32_t local_entity_id()const{return local_id_;}
    bool verified_avatar_bounds(const EntityState&,bool exact_registry_identity,Box&)const;
    bool verified_avatar_camera_bounds(const EntityState&,bool exact_registry_identity,Box&,double& eye)const;
    bool verified_entity_bounds(const EntityState&,bool exact_registry_identity,Box&)const;
    const std::string& container_title()const{return title_;}
    const std::string& death_message()const{return death_message_;}
    int32_t camera_entity_id()const{return camera_entity_;}
    const LegacyRecipeCatalog767& legacy_recipe_catalog()const{return legacy_recipes_;}
    bool encode_legacy_place(const GameplayEvent&,Bytes&) const;
    const RecipeBookSettings779& recipe_book_settings()const{return recipe_settings_;}
    const std::map<int32_t,BlockDestruction779>& block_destruction()const{return block_destruction_;}
    uint32_t container_type()const{return pending_type_;}
private:
    uint32_t wire_protocol_=779;RegistryMappingView registry_mapping_{};
    LegacyRecipeCatalog767 legacy_recipes_;std::set<std::string> legacy_unlocked_;
    uint32_t last_slot_component_=UINT32_MAX;
    int32_t pending_container_=-1;
    uint32_t pending_type_=0;
    std::string title_,death_message_;int32_t camera_entity_=-1;RecipeBookSettings779 recipe_settings_{};
    ServerNotices notices_;
    MultiplayerInfo779 multiplayer_info_;
    bool chat_visible_=false,chat_signature_present_=false;
    ChatSignature779 chat_signature_{};
    struct SignedChatRow{ChatSignature779 signature;uint64_t row_revision=0,action_revision=0;};
    std::vector<SignedChatRow> signed_chat_rows_;uint64_t last_chat_row_=0;
    std::vector<ChatSignature779> chat_cache_;
    std::vector<Bytes> chat_roots_;
    std::vector<ChatActionRecord779> chat_actions_;
    CommandTree779 commands_;
    uint64_t chat_action_revision_=0;
    uint64_t record_chat_actions(const std::string&,std::vector<ChatAction779>);
    PlayerVitals vitals_{};
    PlayerAbilities779 abilities_{};
    int32_t local_id_=-1;
    std::map<int32_t,EntitySurvival779> survival_;
    std::map<int32_t,BlockDestruction779> block_destruction_;
    std::map<int32_t,std::vector<int32_t>> passengers_;
    std::map<int32_t,int32_t> leashes_;
};
}
