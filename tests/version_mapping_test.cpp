#include "version_mapping.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
    uint32_t value=UINT32_MAX,reverse=UINT32_MAX;
    for(uint32_t id=0;id<35723;++id){assert(canonical_registry_id(777,RegistryDomain::block_state,id,value)&&value<37840&&wire_registry_id(777,RegistryDomain::block_state,value,reverse)&&reverse==id);}
    assert(!canonical_registry_id(777,RegistryDomain::block_state,35723,value));
    assert(canonical_registry_id(777,RegistryDomain::block_state,8633,value)&&value==9045);
    assert(canonical_registry_id(777,RegistryDomain::block_state,8634,value)&&value==9047);
    for(uint32_t id=0;id<1658;++id){assert(canonical_registry_id(777,RegistryDomain::item,id,value)&&wire_registry_id(777,RegistryDomain::item,value,reverse)&&reverse==id);}
    for(uint32_t id=0;id<144;++id){assert(canonical_packet_id(777,PacketDomain::play,PacketDirection::clientbound,id,value)&&wire_packet_id(777,PacketDomain::play,PacketDirection::clientbound,value,reverse)&&reverse==id);}
    assert(!wire_packet_id(777,PacketDomain::play,PacketDirection::clientbound,2,value)); // new add_entity_motion
    assert(canonical_packet_id(777,PacketDomain::play,PacketDirection::clientbound,46,value)&&value==47);
    assert(canonical_packet_id(778,PacketDomain::play,PacketDirection::clientbound,47,value)&&value==47);
    assert(!canonical_packet_id(766,PacketDomain::play,PacketDirection::clientbound,47,value));
    for(uint32_t id=0;id<29671;++id){assert(canonical_registry_id(774,RegistryDomain::block_state,id,value)&&value<37840&&wire_registry_id(774,RegistryDomain::block_state,value,reverse)&&reverse==id);}
    for(uint32_t id=0;id<1505;++id){assert(canonical_registry_id(774,RegistryDomain::item,id,value)&&wire_registry_id(774,RegistryDomain::item,value,reverse)&&reverse==id);}
    for(uint32_t id=0;id<139;++id){assert(canonical_packet_id(774,PacketDomain::play,PacketDirection::clientbound,id,value)&&wire_packet_id(774,PacketDomain::play,PacketDirection::clientbound,value,reverse)&&reverse==id);}
    assert(!canonical_registry_id(774,RegistryDomain::block_state,29671,value));
    assert(!canonical_registry_id(774,RegistryDomain::item,1505,value));
    for(uint32_t id=0;id<26684;++id){assert(canonical_registry_id(767,RegistryDomain::block_state,id,value)&&value<37840&&wire_registry_id(767,RegistryDomain::block_state,value,reverse)&&reverse==id);}
    for(uint32_t id=0;id<1333;++id){assert(canonical_registry_id(767,RegistryDomain::item,id,value)&&wire_registry_id(767,RegistryDomain::item,value,reverse)&&reverse==id);}
    for(uint32_t id=0;id<124;++id){assert(canonical_packet_id(767,PacketDomain::play,PacketDirection::clientbound,id,value)&&wire_packet_id(767,PacketDomain::play,PacketDirection::clientbound,value,reverse)&&reverse==id);}
    assert(!canonical_registry_id(767,RegistryDomain::block_state,26684,value));
    std::puts("Factual 26.3/777 registry and packet ID maps exhaustive state/item and roundtrip PASS; no adapter admission claim");
}
