#pragma once
#include "native_compatibility_identity.hpp"
#include "fabric_channels_767.hpp"
#include <array>
namespace mc {
using FabricDigest767=std::array<uint8_t,32>;
struct FabricCompatibilityOffer767{
 std::string game,loader,api,module,version;
 FabricDigest767 artifacts{},blockstates{};
};
bool fabric_identity_digest_767(const NativeCompatibilityIdentity&,FabricDigest767&);
bool decode_fabric_compatibility_767(const uint8_t*,size_t,FabricCompatibilityOffer767&);
// This is an independently defined original native-module protocol, NOT
// claimed universal Fabric metadata or a substitute for registry sync.
class FabricCompatibilityGate767 {
 NativeCompatibilityIdentity identity_{};
 std::string module_;
 FabricDigest767 artifacts_{},blocks_{};
 uint64_t generation_=0;bool accepted_=false,failed_=false;
public:
 bool begin(uint64_t,const NativeCompatibilityIdentity&,std::string_view module,const FabricDigest767& expected_blocks);
 bool receive(uint64_t,FabricPhase767,const uint8_t*,size_t);
 bool verified(uint64_t generation)const{return generation&&generation_==generation&&accepted_&&!failed_;}
 void clear(){*this=FabricCompatibilityGate767{};}
};
}
