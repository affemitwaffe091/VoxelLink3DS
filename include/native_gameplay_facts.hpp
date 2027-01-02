#pragma once
#include "gameplay.hpp"
#include "native_compatibility_identity.hpp"
#include <istream>
#include <map>
#include <string_view>
namespace mc {
// Stable instance-native IDs. Never use as unremapped wire registry numbers.
inline constexpr uint16_t native_shape_unknown=65535;
inline constexpr size_t native_fact_file_cap=12*1024*1024;
inline constexpr size_t native_fact_resident_cap=16*1024*1024;
enum class NativeFactError:uint8_t {none,identity,receipt,header,registry,shapes,states,items,entities,mining,recipes,components,environment,tags,oversize,tail};
struct NativeProperty {std::string name;std::vector<std::string> values;};
struct NativeStateFact {
    uint32_t id=0;
    std::vector<uint8_t> values;
    uint16_t collision=native_shape_unknown, selection=native_shape_unknown;
    float hardness=-2,friction=-1,speed_factor=-1,jump_factor=-1;
    uint8_t flags=0; // 1 correct tool required, 2 requirement known, 4 custom/context-dependent
};
struct NativeBlockFact {
    uint32_t id=0,default_state=0;
    std::vector<NativeProperty> properties;
    std::vector<NativeStateFact> states; // actual StateManager order, never sorted by name
};
struct NativeItemFact {uint32_t id=0;uint16_t max_stack=0;uint32_t max_damage=UINT32_MAX;bool custom=false;};
struct NativeEntityFact {uint32_t id=0;float width=-1,height=-1,eye=-1;bool dynamic=false;};
struct NativeRecipeIngredient {std::vector<uint32_t> alternatives;uint32_t remainder=UINT32_MAX;};
struct NativeRecipeFact {std::string id,serializer;uint8_t category=0,kind=2,width=0,height=0;uint32_t output=0;uint16_t amount=0;std::vector<NativeRecipeIngredient> ingredients;};
struct NativeComponentDefault {std::string id,json;}; // inert exact reference serialization; never execution
struct NativeItemComponents {uint32_t id=0;std::vector<NativeComponentDefault> values;};
struct NativeEnvironmentFact {uint32_t id=0;float water=-1,lava=-1,stuck_xz=-1,stuck_y=-1;uint8_t flags=0;int8_t bubble=0,interaction=-1;};
using NativeFactTagTable=std::map<std::string,std::vector<uint32_t>>;
struct NativeItemInteraction {uint32_t id=0;int8_t interaction=-1;};
struct NativeMiningFact {uint32_t state=0,item=0;float speed=0;bool correct_tool=false;};
class NativeGameplayFacts {
    struct Entry {uint32_t id;std::string name;};
    struct Registry {std::vector<Entry> names;std::vector<std::pair<uint32_t,uint32_t>> ids;};
    NativeCompatibilityIdentity identity_;
    std::string source_sha256_;
    std::map<std::string,Registry,std::less<>> registries_;
    std::vector<std::vector<Box>> shapes_;
    std::vector<NativeBlockFact> blocks_;
    std::vector<NativeItemFact> items_;
    std::vector<NativeEntityFact> entities_;
    std::vector<NativeMiningFact> mining_;
    std::vector<std::pair<uint32_t,std::pair<uint32_t,uint32_t>>> state_index_;
    std::vector<NativeRecipeFact> recipes_;
    std::vector<NativeItemComponents> components_;
    std::vector<std::pair<uint32_t,uint32_t>> recipe_output_index_;
    bool project_ids(const std::array<const ItemStack*,9>&,unsigned,const ItemStack&,std::array<uint32_t,9>&,const std::vector<std::string>* proven)const;
    std::vector<NativeEnvironmentFact> environment_;
    std::vector<NativeItemInteraction> interactions_;
    std::map<std::string,NativeFactTagTable,std::less<>> tags_;
    size_t estimated_bytes_=0;
    bool valid_=false,receipt_verified_=false;
    uint16_t format_=0;
    NativeFactError error_=NativeFactError::none;
public:
    // The source digest and complete artifact identity MUST originate from a
    // verified selected instance manifest, never the incoming server/file itself.
    // Caller also verifies the whole NFG file against its independent receipt.
    // Failure revokes old facts so stale instance data cannot be advertised.
    bool load(std::istream&,const NativeCompatibilityIdentity&,std::string_view expected_source_sha256,size_t resident_budget=native_fact_resident_cap);
    void clear(){*this=NativeGameplayFacts{};}
    bool valid()const{return valid_;}
    bool receipt_verified()const{return valid_&&receipt_verified_;}
    uint16_t format()const{return valid_?format_:0;}
    NativeFactError error()const{return error_;}
    size_t estimated_resident_bytes()const{return estimated_bytes_;}
    // Exact independent whole-file receipt verified before and after bounded parse.
    bool load_verified_file(const std::string& path,const NativeCompatibilityIdentity&,std::string_view expected_source_sha256,uint32_t expected_bytes,std::string_view expected_sha1,std::string_view expected_sha512,size_t resident_budget=native_fact_resident_cap);
    bool compatible(const NativeCompatibilityIdentity& id,std::string_view digest)const{return valid_&&identity_==id&&source_sha256_==digest;}
    bool entry(std::string_view registry,std::string_view name,uint32_t& local)const;
    std::string_view name(std::string_view registry,uint32_t local)const;
    bool namespace_entries(std::string_view registry,std::string_view name_space,std::vector<uint32_t>& out)const;
    // Exact Fabric module handshake witness; hashes actual complete ordered
    // StateManager tuples, not raw numeric IDs or visual blockstate JSON.
    bool blockstate_order_digest(std::array<uint8_t,32>& out)const;
    bool ordered_states(std::string_view registry,std::string_view name,std::vector<uint32_t>& out)const;
    const NativeBlockFact* block(uint32_t local)const;
    const NativeStateFact* state(uint32_t local,const NativeBlockFact** owner=nullptr)const;
    bool property_value(uint32_t state,std::string_view property,std::string_view& out)const;
    bool canonical_properties(uint32_t local,std::string& out)const;
    const std::vector<Box>* shape(uint32_t state,bool selection)const;
    const NativeItemFact* item(uint32_t local)const;
    const NativeEntityFact* entity(uint32_t local)const;
    const NativeMiningFact* mining(uint32_t state,uint32_t item)const;
    const std::vector<NativeRecipeFact>& recipes()const{return recipes_;}
    const NativeItemComponents* default_components(uint32_t local)const;
    // Members use stable native IDs, not raw server numbers. Exact live
    // table comparison permits mining rules only when tags match.
    bool matches_tags(std::string_view registry,const NativeFactTagTable& observed)const;
    int tag_contains(std::string_view registry,std::string_view tag,uint32_t local)const;
    const NativeEnvironmentFact* environment(uint32_t state)const;
    int item_interaction(uint32_t item)const;
    int block_interaction(uint32_t state)const;
    static int item_interaction_callback(void*,uint32_t);
    static int block_interaction_callback(void*,uint32_t);
    BlockCell classify(uint32_t state,bool world_loaded)const;
    size_t copy_shape(uint32_t state,bool selection,Box* out,size_t cap)const;
    // Predict only static witnessed rows with current authoritative attribute
    // values. Unsupported context/modified tool/instant return 0.
    uint32_t mining_ticks(uint32_t state,const ItemStack&,bool bare,const MovementTuning&,bool ground,bool eye_water,bool allow_compiled_custom=false)const;
    // Exact server recipe packet comparison. Ingredient alternatives compare
    // resolved IDs; recipe remainder is supplied by the matching runtime facts,
    // never guessed from observed output or unverified packet metadata.
    bool matches_crafting_definition(const NativeRecipeFact& observed)const;
    bool craft_projection(const std::array<ItemStack,9>&,unsigned dimension,const ItemStack& observed,std::array<ItemStack,9>& remainder,const std::vector<std::string>* proven=nullptr)const;
    bool craft_grid_projection(const std::array<ItemStack,4>&,const ItemStack& observed,std::array<ItemStack,4>& remainder,const std::vector<std::string>* proven=nullptr)const;
    static uint32_t stack_limit_callback(void*,uint32_t);
    static uint32_t max_damage_callback(void*,uint32_t);
    static uint32_t mining_callback(void*,uint32_t,const ItemStack&,bool,const MovementTuning&,bool,bool);
    static bool craft_table_callback(void*,const std::array<ItemStack,9>&,ItemStack,std::array<ItemStack,9>&);
    static bool craft_grid_callback(void*,const std::array<ItemStack,4>&,ItemStack,std::array<ItemStack,4>&);
    size_t state_count()const{return state_index_.size();}
    size_t registry_count()const{return registries_.size();}
    // Independently useful static callback adapters; no network ACK or
    // executable capability is implied merely by successfully loading data.
    static bool entry_callback(void*,std::string_view,std::string_view,uint32_t&);
    static bool states_callback(void*,std::string_view,std::string_view,std::vector<uint32_t>&);
};
}
