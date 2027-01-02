#pragma once
#include "native_gameplay_facts.hpp"
#include "native_module_registry.hpp"
namespace mc {
// Independently implemented static-content contract. A compatible simple mod
// can use ordinary authoritative Minecraft block/item interactions. This
// is not a general Java mod runtime; custom code, entities or unverified
// state classes require their own compiled native handler.
struct NativeStaticBlockSupport {
    std::string identifier;
    uint32_t expected_states=0;
    int interaction=0;
    // Reviewed compiled contract may explicitly allow a custom client-required
    // block whose interaction is ordinary server-authoritative use only and
    // whose geometry/motion facts are complete. No custom outcome prediction.
    bool server_authoritative_custom=false,static_mining=false;
};
struct NativeStaticItemSupport {
    std::string identifier;
    uint16_t max_stack=0;
    uint32_t max_damage=0;
    int interaction=0;
};
struct NativeStaticContentContract {
    std::string module_id,name_space;
    std::vector<NativeStaticBlockSupport> blocks;
    std::vector<NativeStaticItemSupport> items;
    std::vector<std::string> recipes;
};
class NativeStaticContentModule {
    NativeGameplayFacts* facts_=nullptr;
    NativeCompatibilityIdentity identity_{};
    std::string source_;
    std::vector<uint32_t> states_,items_,custom_mining_states_;
    uint64_t connection_=0,world_=0;
    bool prepared_=false,world_active_=false;
    bool configure(const NativeModuleContext&);
    void enter(const NativeModuleContext&);
    void leave(const NativeModuleContext&);
    void disconnect(const NativeModuleContext&);
public:
    bool prepare(const NativeStaticContentContract&,NativeGameplayFacts&,const NativeCompatibilityIdentity&,std::string_view source);
    NativeModuleHooks hooks();
    bool ready(uint64_t connection,uint64_t world)const;
    bool supports_state(uint32_t state)const;
    bool supports_item(uint32_t item)const;
    bool custom_mining(uint32_t state,uint64_t connection,uint64_t world)const;
    static bool custom_mining_callback(void*,uint32_t,uint64_t,uint64_t);
    // Explicit user action only; uses the ordinary authoritative interaction
    // path and never locally changes block state, inventory or result.
    bool request_use(Gameplay&,const WorldQuery&,int hand,uint64_t connection,uint64_t world)const;
    void clear();
};
}
