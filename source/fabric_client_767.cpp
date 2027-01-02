#include "client_session.hpp"
#include "native_gameplay_facts.hpp"
#include "native_module_registry.hpp"
#include <new>
namespace mc {
namespace {
struct VerifiedBinding767 {
    NativeGameplayFacts* facts=nullptr;
    NativeModuleRegistry* modules=nullptr;
    NativeCompatibilityIdentity identity;
    std::string source;
    FabricClientHooks767 hooks;
    // Owned by ClientSession for the lifetime of the registered callbacks.
    std::function<bool(const FabricRegistrySync767&,const NativeRegistryRemap767&,uint64_t,uint64_t)> install;
};
bool binding_live(void* p,uint64_t connection){
    auto* b=static_cast<VerifiedBinding767*>(p);
    constexpr uint32_t required=native_registry|native_network;
    return b&&b->facts&&b->modules&&b->facts->receipt_verified()&&b->facts->compatible(b->identity,b->source)&&
      b->modules->matches_active_identity(connection,b->identity)&&(b->modules->active_capabilities(connection)&required)==required;
}
}
bool ClientSession::configure_fabric_767(NativeGameplayFacts& facts,const NativeCompatibilityIdentity& identity,std::string_view source,
       NativeModuleRegistry& modules,const std::vector<FabricModuleChannel767>& validated_channels,FabricClientHooks767 hooks){
    const auto generation=connection_generation();
    if(fabric_session_||!online_mode_||!active()||protocol_.state()!=State::login||protocol_.selected_protocol()!=767||
       !hooks.install||!hooks.world||!hooks.retire||!identity.valid()||identity.game_version!="1.21.1"||identity.protocol!=767||
       !facts.receipt_verified()||!facts.compatible(identity,source))return false;
    auto binding=std::make_shared<VerifiedBinding767>();
    binding->facts=&facts;binding->modules=&modules;binding->identity=identity;binding->source=source;binding->hooks=hooks;
    if(!binding_live(binding.get(),generation))return false;
    for(const auto& channel:validated_channels)if(!(modules.module_capabilities(generation,channel.module)&native_network))return false;
    binding->install=[this,hooks](const FabricRegistrySync767& sync,const NativeRegistryRemap767& remap,uint64_t epoch,uint64_t gen){
        if(gen!=connection_generation()||!registries_||protocol_.state()!=State::config)return false;
        // Only the presently implemented block/item codec families are
        // admitted. Other modded registry types require reviewed native
        // codecs before the direct receiver can complete their mapping.
        for(const auto& table:sync.tables())if(table.registry!="minecraft:block"&&table.registry!="minecraft:item")return false;
        for(const auto& table:sync.tables()){
            std::vector<ModEntry> rows;rows.reserve(table.entries.size());
            for(const auto& item:table.entries){
                uint32_t local;if(!remap.inbound(epoch,table.registry,item.raw,local))return false;
                rows.push_back({local,item.name});
            }
            if(!registries_->replace(table.registry,rows)){registries_->clear();return false;}
        }
        if(!protocol_.install_registry_mapping(remap.view(epoch)))return false;
        gameplay_wire_.set_registry_mapping(remap.view(epoch));
        // Caller must verify actual server identity and activate matching
        // resource/gameplay behavior. If refused, no complete packet is queued.
        if(!hooks.install(hooks.user,sync,remap,epoch,gen,world_generation_))return false;
        if(hooks.tags)hooks.tags(hooks.user,protocol_.registry_tags(),gen,world_generation_);
        return true;
    };
    FabricAdmission767 admission{binding.get(),
        [](void* p,const FabricRegistrySync767& s,const NativeRegistryRemap767& m,uint64_t e,uint64_t g){
            auto* b=static_cast<VerifiedBinding767*>(p);return binding_live(b,g)&&b->install&&b->install(s,m,e,g);
        },binding_live};
    auto session=std::unique_ptr<FabricSession767>(new(std::nothrow) FabricSession767);
    if(!session||!session->begin_verified(generation,{&facts,NativeGameplayFacts::entry_callback,NativeGameplayFacts::states_callback},admission,validated_channels))return false;
    if(!protocol_.require_native_registry_mapping())return false;
    fabric_owner_=std::move(binding);fabric_session_=std::move(session);fabric_hooks_=hooks;
    protocol_.on_tags=[this](const RegistryTags779& tags){if(fabric_session_&&fabric_hooks_.tags)fabric_hooks_.tags(fabric_hooks_.user,tags,connection_generation(),world_generation_);};
    protocol_.validate_configuration_complete=[this]{return fabric_session_&&fabric_session_->configuration_ready(connection_generation());};
    return true;
}
}
