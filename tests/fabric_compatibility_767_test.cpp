#include "fabric_compatibility_767.hpp"
#include <cassert>
#include <vector>
using namespace mc;
static void text(std::vector<uint8_t>& b,std::string_view s){b.push_back(uint8_t(s.size()));b.insert(b.end(),s.begin(),s.end());}
int main(){
 NativeCompatibilityIdentity id{"1.21.1","0.15.11","0.116.19+1.21.1",767,{{"example","1.0.0",1024,std::string(40,'1'),std::string(128,'2')}}};
 FabricDigest767 digest{},expected={0xc7,0xe5,0x09,0x2c,0x6d,0xf9,0xd5,0xd4,0xe2,0x70,0x17,0xd3,0x91,0xf8,0x23,0x81,0xd2,0x7d,0x94,0x45,0x73,0x38,0x46,0x9a,0xbb,0x7c,0x05,0x99,0x7a,0x2d,0xc2,0x55};
 assert(fabric_identity_digest_767(id,digest)&&digest==expected);
 FabricDigest767 states;states.fill(7);
 std::vector<uint8_t> packet{1};text(packet,id.game_version);text(packet,id.fabric_loader);text(packet,id.fabric_api);text(packet,"example");text(packet,"1.0.0");
 packet.insert(packet.end(),digest.begin(),digest.end());packet.insert(packet.end(),states.begin(),states.end());
 FabricCompatibilityGate767 gate;assert(gate.begin(9,id,"example",states));assert(!gate.receive(8,FabricPhase767::configuration,packet.data(),packet.size()));
 assert(gate.receive(9,FabricPhase767::configuration,packet.data(),packet.size())&&gate.verified(9));assert(!gate.receive(9,FabricPhase767::configuration,packet.data(),packet.size())&&!gate.verified(9));
 gate.clear();assert(gate.begin(10,id,"example",states));packet.back()^=1;assert(!gate.receive(10,FabricPhase767::configuration,packet.data(),packet.size())&&!gate.verified(10));
 packet.back()^=1;FabricCompatibilityOffer767 out;assert(decode_fabric_compatibility_767(packet.data(),packet.size(),out));
 for(size_t n=0;n<packet.size();n++)assert(!decode_fabric_compatibility_767(packet.data(),n,out));
 packet.push_back(0);assert(!decode_fabric_compatibility_767(packet.data(),packet.size(),out));
}
