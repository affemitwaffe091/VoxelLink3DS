#include "version_mapping.hpp"
#include "version_mapping777.generated.hpp"
#include "version_mapping774.generated.hpp"
#include "version_mapping767.generated.hpp"
namespace mc {
namespace {
struct Mapping {const MappingRun* runs;size_t count;};
template<size_t N> constexpr Mapping view(const MappingRun(&runs)[N]){return {runs,N};}
Mapping registry(uint32_t protocol,RegistryDomain domain){
    switch(domain){
#define VL_MAP(name) case RegistryDomain::name:return protocol==767?view(mapping767::name):protocol==774?view(mapping774::name):view(mapping777::name)
    VL_MAP(block_state);VL_MAP(block);VL_MAP(item);VL_MAP(entity_type);VL_MAP(data_component_type);VL_MAP(mob_effect);VL_MAP(attribute);
    VL_MAP(menu);VL_MAP(particle_type);VL_MAP(sound_event);VL_MAP(command_argument_type);
    VL_MAP(block_entity_type);VL_MAP(game_event);VL_MAP(recipe_serializer);VL_MAP(recipe_type);VL_MAP(enchantment_effect_component_type);
    VL_MAP(stat_type);VL_MAP(fluid);VL_MAP(villager_type);VL_MAP(villager_profession);
#undef VL_MAP
    case RegistryDomain::command_suggestion_type:return {}; // legacy identifier codec, not numeric registry
    }
    return {};
}
Mapping packet(uint32_t protocol,PacketDomain phase,PacketDirection direction){
    if(phase==PacketDomain::configuration)return direction==PacketDirection::clientbound?(protocol==767?view(mapping767::configuration_clientbound):protocol==774?view(mapping774::configuration_clientbound):view(mapping777::configuration_clientbound)):(protocol==767?view(mapping767::configuration_serverbound):protocol==774?view(mapping774::configuration_serverbound):view(mapping777::configuration_serverbound));
    if(phase==PacketDomain::play)return direction==PacketDirection::clientbound?(protocol==767?view(mapping767::play_clientbound):protocol==774?view(mapping774::play_clientbound):view(mapping777::play_clientbound)):(protocol==767?view(mapping767::play_serverbound):protocol==774?view(mapping774::play_serverbound):view(mapping777::play_serverbound));
    return {};
}
bool map_id(uint32_t protocol,Mapping mapping,uint32_t in,uint32_t& out,bool inverse){
    if(in>0x7fffffffu)return false;
    if(protocol==778||protocol==779){out=in;return true;}
    if((protocol!=767&&protocol!=777&&protocol!=774)||!mapping.runs)return false;
    if(!inverse){
        size_t lo=0,hi=mapping.count;
        while(lo<hi){const size_t mid=lo+(hi-lo)/2;const auto& r=mapping.runs[mid];
            if(in<r.wire)hi=mid;else if(in-r.wire>=r.length)lo=mid+1;else{out=r.canonical+(in-r.wire);return true;}
        }
        return false;
    }
    // Canonical ordinals are reordered in certain registries. Reverse mapping
    // scans bounded factual runs and refuses any ambiguous result.
    uint32_t candidate=0;bool found=false;
    for(size_t i=0;i<mapping.count;++i){const auto& r=mapping.runs[i];
        if(in>=r.canonical&&in-r.canonical<r.length){if(found)return false;candidate=r.wire+(in-r.canonical);found=true;}
    }
    if(found)out=candidate;
    return found;
}
}
bool registry_domain_for_name(std::string_view name,RegistryDomain& out){
#define VL_DOMAIN(n) if(name=="minecraft:" #n){out=RegistryDomain::n;return true;}
    VL_DOMAIN(block);VL_DOMAIN(item);VL_DOMAIN(entity_type);VL_DOMAIN(data_component_type);VL_DOMAIN(mob_effect);VL_DOMAIN(attribute);VL_DOMAIN(menu);VL_DOMAIN(particle_type);VL_DOMAIN(sound_event);
    VL_DOMAIN(command_argument_type);VL_DOMAIN(command_suggestion_type);VL_DOMAIN(block_entity_type);VL_DOMAIN(game_event);VL_DOMAIN(recipe_serializer);VL_DOMAIN(recipe_type);VL_DOMAIN(enchantment_effect_component_type);
    VL_DOMAIN(stat_type);VL_DOMAIN(fluid);VL_DOMAIN(villager_type);VL_DOMAIN(villager_profession);
#undef VL_DOMAIN
    return false;
}
std::string_view registry_domain_name(RegistryDomain d){
 switch(d){
#define VL_DOMAIN(n) case RegistryDomain::n:return "minecraft:" #n
 VL_DOMAIN(block);VL_DOMAIN(item);VL_DOMAIN(entity_type);VL_DOMAIN(data_component_type);VL_DOMAIN(mob_effect);VL_DOMAIN(attribute);VL_DOMAIN(menu);VL_DOMAIN(particle_type);VL_DOMAIN(sound_event);
 VL_DOMAIN(command_argument_type);VL_DOMAIN(command_suggestion_type);VL_DOMAIN(block_entity_type);VL_DOMAIN(game_event);VL_DOMAIN(recipe_serializer);VL_DOMAIN(recipe_type);VL_DOMAIN(enchantment_effect_component_type);
 VL_DOMAIN(stat_type);VL_DOMAIN(fluid);VL_DOMAIN(villager_type);VL_DOMAIN(villager_profession);
#undef VL_DOMAIN
 case RegistryDomain::block_state:return "minecraft:block";
 }
 return {};
}
bool RegistryMappingView::remapped(RegistryDomain d)const{return context&&valid()&&has(context,generation,registry_domain_name(d));}
bool RegistryMappingView::inbound(RegistryDomain d,uint32_t raw,uint32_t& local)const{
 if(!valid())return false;
 if(remapped(d))return map(context,generation,registry_domain_name(d),raw,local,d==RegistryDomain::block_state,false);
 return canonical_registry_id(protocol,d,raw,local);
}
bool RegistryMappingView::outbound(RegistryDomain d,uint32_t local,uint32_t& raw)const{
 if(!valid())return false;
 if(remapped(d))return map(context,generation,registry_domain_name(d),local,raw,d==RegistryDomain::block_state,true);
 return wire_registry_id(protocol,d,local,raw);
}
bool canonical_registry_id(uint32_t p,RegistryDomain d,uint32_t id,uint32_t& out){return map_id(p,registry(p,d),id,out,false);}
bool wire_registry_id(uint32_t p,RegistryDomain d,uint32_t id,uint32_t& out){return map_id(p,registry(p,d),id,out,true);}
bool canonical_packet_id(uint32_t p,PacketDomain d,PacketDirection f,uint32_t id,uint32_t& out){return map_id(p,packet(p,d,f),id,out,false);}
bool wire_packet_id(uint32_t p,PacketDomain d,PacketDirection f,uint32_t id,uint32_t& out){return map_id(p,packet(p,d,f),id,out,true);}
}
