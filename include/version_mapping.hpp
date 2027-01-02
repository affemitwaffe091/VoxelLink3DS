#pragma once
#include <cstddef>
#include <cstdint>
#include <string_view>
namespace mc {
// Factual registry and packet IDs are normalized separately from wire layout.
// Runtime registries (biome/dimension/recipes, etc.) remain session-specific.
enum class RegistryDomain : uint8_t {
    block_state,block,item,entity_type,data_component_type,mob_effect,attribute,menu,particle_type,sound_event,
    command_argument_type,command_suggestion_type,block_entity_type,game_event,recipe_serializer,recipe_type,
    enchantment_effect_component_type,stat_type,fluid,villager_type,villager_profession
};
enum class PacketDomain : uint8_t { configuration,play };
enum class PacketDirection : uint8_t { clientbound,serverbound };
struct MappingRun{uint32_t wire,canonical,length;};
// Returns false for absent/unsupported IDs; out is never changed on failure.
// The existence of a mapping is not a declaration of full version support.
bool registry_domain_for_name(std::string_view,RegistryDomain&);
std::string_view registry_domain_name(RegistryDomain);
bool canonical_registry_id(uint32_t protocol,RegistryDomain,uint32_t wire,uint32_t& canonical);
bool wire_registry_id(uint32_t protocol,RegistryDomain,uint32_t canonical,uint32_t& wire);
bool canonical_packet_id(uint32_t protocol,PacketDomain,PacketDirection,uint32_t wire,uint32_t& canonical);
bool wire_packet_id(uint32_t protocol,PacketDomain,PacketDirection,uint32_t canonical,uint32_t& wire);
// Never infer raw IDs for an explicitly remapped registry. A missing entry
// in a committed server map is unsupported; static fallback only for a
// registry the peer did NOT remap. Views are owner-thread/session scoped.
struct RegistryMappingView {
    uint32_t protocol=779;const void* context=nullptr;uint64_t generation=0;
    bool (*ready)(const void*,uint64_t)=nullptr;
    bool (*has)(const void*,uint64_t,std::string_view)=nullptr;
    bool (*map)(const void*,uint64_t,std::string_view,uint32_t,uint32_t&,bool state,bool outward)=nullptr;
    bool valid()const{return !context||(protocol==767&&generation&&ready&&has&&map&&ready(context,generation));}
    bool remapped(RegistryDomain)const;
    bool inbound(RegistryDomain,uint32_t wire,uint32_t& local)const;
    bool outbound(RegistryDomain,uint32_t local,uint32_t& wire)const;
};
}
