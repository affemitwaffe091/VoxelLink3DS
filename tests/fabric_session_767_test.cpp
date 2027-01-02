#include "fabric_session_767.hpp"
#include <cassert>
using namespace mc;
static bool entry(void*,std::string_view registry,std::string_view name,uint32_t& id){if(registry!="minecraft:item"||name!="example:token")return false;id=0x10000000;return true;}
static bool states(void*,std::string_view,std::string_view,std::vector<uint32_t>&){return false;}
struct Gate{bool valid=true,admit=true,committed=false,decoded=false;};
static bool valid(void* p,uint64_t g){return g==7&&static_cast<Gate*>(p)->valid;}
static bool commit(void* p,const FabricRegistrySync767& sync,const NativeRegistryRemap767& remap,uint64_t epoch,uint64_t g){auto& a=*static_cast<Gate*>(p);uint32_t x;assert(sync.tables().size()==1&&g==7&&remap.inbound(epoch,"minecraft:item",42,x)&&x==0x10000000);a.committed=true;return a.admit;}
static bool payload(void* p,FabricPhase767 phase,const uint8_t* bytes,size_t n){auto& a=*static_cast<Gate*>(p);a.decoded=phase==FabricPhase767::play&&n==1&&bytes[0]==9;return a.decoded;}
static void str(std::vector<uint8_t>& b,std::string_view s){b.push_back(uint8_t(s.size()));b.insert(b.end(),s.begin(),s.end());}
int main(){using P=FabricPhase767;FabricSession767 s;Gate gate;
 NativeRegistryFacts767 facts{nullptr,entry,states};FabricAdmission767 admission{&gate,commit,valid};
 std::vector<FabricModuleChannel767> modules{{"example",{"example:payload",2,true,true,true},16,&gate,payload}};
 assert(s.begin_verified(7,facts,admission,modules));
 FabricReply767 reply;std::string peer="fabric:registry/sync/complete";
 assert(s.receive(7,P::configuration,"minecraft:register",(const uint8_t*)peer.data(),peer.size(),reply)==FabricPayloadResult767::handled);
 assert(reply.channel=="minecraft:register"&&std::string(reply.bytes.begin(),reply.bytes.end())=="fabric:registry/sync/direct"&&s.reply_sent(7,reply,true));
 std::vector<uint8_t> table{1};str(table,"");table.push_back(1);str(table,"item");table.push_back(1);str(table,"example");table.insert(table.end(),{1,42,1});str(table,"token");
 assert(s.receive(7,P::configuration,"fabric:registry/sync/direct",table.data(),table.size(),reply)==FabricPayloadResult767::handled&&reply.channel.empty()&&!gate.committed);
 assert(s.receive(7,P::configuration,"fabric:registry/sync/direct",nullptr,0,reply)==FabricPayloadResult767::handled&&gate.committed&&reply.registry_ack&&reply.bytes.empty());
 assert(!s.configuration_ready(7)&&s.reply_sent(7,reply,true)&&s.configuration_ready(7));
 auto old=s.mapping();uint32_t x;assert(old.inbound(RegistryDomain::item,42,x)&&x==0x10000000);
 assert(s.game_join(7,reply)&&reply.channel=="minecraft:register"&&s.reply_sent(7,reply,true));
 peer="example:payload";assert(s.receive(7,P::play,"minecraft:register",(const uint8_t*)peer.data(),peer.size(),reply)==FabricPayloadResult767::handled&&reply.channel.empty());
 uint8_t n=9;assert(s.receive(7,P::play,peer,&n,1,reply)==FabricPayloadResult767::handled&&gate.decoded);
 assert(s.send_permitted(7,P::play,"example",peer,16)&&!s.send_permitted(7,P::play,"other",peer,16)&&!s.send_permitted(7,P::play,"example",peer,17));
 assert(s.reconfigure(7)&&!old.inbound(RegistryDomain::item,42,x)&&!s.configuration_ready(7));
 peer="fabric:registry/sync/complete";assert(s.receive(7,P::configuration,"minecraft:register",(const uint8_t*)peer.data(),peer.size(),reply)==FabricPayloadResult767::handled&&s.reply_sent(7,reply,true));
 gate.admit=false;assert(s.receive(7,P::configuration,"fabric:registry/sync/direct",table.data(),table.size(),reply)==FabricPayloadResult767::handled);
 assert(s.receive(7,P::configuration,"fabric:registry/sync/direct",nullptr,0,reply)==FabricPayloadResult767::rejected&&reply.channel.empty()&&!s.configuration_ready(7));
 s.clear();assert(!s.active(7));
}
