#pragma once
#include <cstddef>
#include <cstdint>
#include <set>
#include <string>
#include <string_view>
#include <vector>
namespace mc {
enum class FabricPhase767:uint8_t{configuration=1,play=2};
struct FabricChannel767{
 std::string id;uint8_t phases=0;bool receive=false,send=false,required_peer=false;
};
// The owner of a validated native module supplies these declarations only
// after exact version/dependency/archive binding; a peer name never enables code.
class FabricChannels767 {
public:
 static constexpr size_t channel_cap=2048,registration_cap=256*1024;
 bool begin(uint64_t generation,const std::vector<FabricChannel767>& validated_local);
 bool phase(uint64_t generation,FabricPhase767);
 bool peer_registration(uint64_t generation,FabricPhase767,bool registration,const uint8_t*,size_t);
 // One explicit initial receipt advertisement per phase, only registered handlers.
 bool initial_advertisement(uint64_t,FabricPhase767,std::vector<uint8_t>&);
 bool can_send(uint64_t,FabricPhase767,std::string_view)const;
 bool can_receive(uint64_t,FabricPhase767,std::string_view)const;
 std::vector<std::string> missing_required(uint64_t,FabricPhase767)const;
 void clear();
private:
 uint64_t generation_=0;FabricPhase767 phase_=FabricPhase767::configuration;bool received_register_=false,advertised_=false;
 std::vector<FabricChannel767> local_;std::set<std::string,std::less<>> peer_;
 bool valid(uint64_t,FabricPhase767)const;
};
}
