#include "fabric_channels_767.hpp"
#include <cassert>
using namespace mc;
int main(){
 FabricChannels767 c;using P=FabricPhase767;
 assert(c.begin(9,{{"fabric:registry/sync/direct",1,true,false,false},{"fabric:registry/sync/complete",1,false,true,true},{"example:ping",2,true,true,true}}));
 std::vector<uint8_t> out;
 assert(!c.initial_advertisement(9,P::configuration,out));assert(!c.can_receive(9,P::configuration,"fabric:registry/sync/direct"));
 std::string a="fabric:registry/sync/complete";assert(c.peer_registration(9,P::configuration,true,(const uint8_t*)a.data(),a.size()));
 assert(c.can_send(9,P::configuration,a)&&c.missing_required(9,P::configuration).empty());
 assert(c.initial_advertisement(9,P::configuration,out)&&std::string(out.begin(),out.end())=="fabric:registry/sync/direct");
 assert(!c.initial_advertisement(9,P::configuration,out));assert(c.can_receive(9,P::configuration,"fabric:registry/sync/direct"));
 assert(!c.can_receive(9,P::configuration,"example:ping"));assert(!c.can_send(9,P::configuration,"fabric:registry/sync/direct"));
 std::string bad=a;bad.push_back(0);assert(!c.peer_registration(9,P::configuration,false,(const uint8_t*)bad.data(),bad.size()));assert(c.can_send(9,P::configuration,a));
 assert(c.phase(9,P::play)&&!c.can_send(9,P::play,a)&&!c.can_receive(9,P::play,"example:ping"));assert(c.missing_required(9,P::play).size()==1);
 std::string ping="example:ping";assert(c.peer_registration(9,P::play,true,(const uint8_t*)ping.data(),ping.size()));assert(c.initial_advertisement(9,P::play,out));
 assert(c.can_send(9,P::play,ping)&&c.can_receive(9,P::play,ping)&&!c.can_receive(8,P::play,ping));
 assert(c.peer_registration(9,P::play,false,(const uint8_t*)ping.data(),ping.size()));assert(!c.can_send(9,P::play,ping));
 c.clear();assert(!c.can_send(9,P::play,ping));assert(!c.begin(10,{{"minecraft:register",1,true,false,false}}));
}
