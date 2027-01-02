#include "fabric_session_767.hpp"
#include <algorithm>
namespace mc { namespace {
constexpr std::string_view direct="fabric:registry/sync/direct",complete="fabric:registry/sync/complete";
bool module_name(std::string_view s){if(s.size()<2||s.size()>64)return false;for(char c:s)if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-'))return false;return true;}
}
void FabricSession767::clear(){
 connection_=0;failed_=ack_pending_=ack_sent_=false;phase_=FabricPhase767::configuration;facts_={};admission_={};channels_.clear();sync_.clear();remap_.clear();
 declarations_.clear();modules_.clear();pending_reply_={};
 // Never reuse a previous configuration epoch within this object.
}
bool FabricSession767::start_phase(){
 if(registry_epoch_==UINT64_MAX)return false;
 ++registry_epoch_;phase_=FabricPhase767::configuration;ack_pending_=ack_sent_=false;pending_reply_={};
 sync_.begin(registry_epoch_);remap_.clear();return channels_.begin(connection_,declarations_);
}
bool FabricSession767::begin_verified(uint64_t gen,const NativeRegistryFacts767& facts,const FabricAdmission767& admission,const std::vector<FabricModuleChannel767>& modules){
 if(!gen||connection_||!facts.entry||!facts.states||!admission.commit||!admission.still_valid||!admission.still_valid(admission.context,gen)||modules.size()>64)return false;
 std::vector<FabricChannel767> declarations{{std::string(direct),1,true,false,false},{std::string(complete),1,false,true,true}};
 for(const auto& m:modules){
  if(!module_name(m.module)||m.channel.id==direct||m.channel.id==complete||(!m.channel.receive&&!m.channel.send)||(m.channel.receive&&!m.decode)||!m.max_payload||m.max_payload>1024*1024)return false;
  declarations.push_back(m.channel);
 }
 connection_=gen;facts_=facts;admission_=admission;modules_=modules;declarations_=std::move(declarations);
 if(!start_phase()){clear();return false;}return true;
}
bool FabricSession767::reconfigure(uint64_t gen){if(!active(gen)||!ack_sent_)return false;return start_phase();}
FabricPayloadResult767 FabricSession767::reject(){failed_=true;ack_pending_=ack_sent_=false;pending_reply_={};sync_.clear();remap_.clear();channels_.clear();return FabricPayloadResult767::rejected;}
bool FabricSession767::game_join(uint64_t gen,FabricReply767& reply){
 reply={};if(!configuration_ready(gen)||phase_!=FabricPhase767::configuration||!channels_.phase(gen,FabricPhase767::play))return false;
 phase_=FabricPhase767::play;
 // Actual Fabric client advertises play receivers after GameJoin, without
 // waiting for an incoming registration. Configuration is different.
 if(channels_.initial_advertisement(gen,phase_,reply.bytes)){reply.channel="minecraft:register";pending_reply_=reply;}
 return true;
}
FabricPayloadResult767 FabricSession767::receive(uint64_t gen,FabricPhase767 phase,std::string_view channel,const uint8_t* data,size_t n,FabricReply767& reply){
 reply={};if(!gen||gen!=connection_)return FabricPayloadResult767::ignored;
 if(!active(gen)||!pending_reply_.channel.empty()||(n&&!data)||phase!=phase_)return reject();
 if(channel=="minecraft:register"||channel=="minecraft:unregister"){
  if(!channels_.peer_registration(gen,phase,channel=="minecraft:register",data,n))return reject();
  if(phase==FabricPhase767::configuration&&channel=="minecraft:register"&&channels_.initial_advertisement(gen,phase,reply.bytes)){
   reply.channel="minecraft:register";pending_reply_=reply;
  }
  return FabricPayloadResult767::handled;
 }
 if(channel==direct){
  if(phase!=FabricPhase767::configuration||ack_sent_||ack_pending_||!channels_.can_receive(gen,phase,channel))return reject();
  const auto status=sync_.receive(registry_epoch_,data,n);
  if(status==FabricFragment767::more)return FabricPayloadResult767::handled;
  if(status!=FabricFragment767::complete||!channels_.can_send(gen,phase,complete)||
     !remap_.install(registry_epoch_,sync_,facts_)||!admission_.commit(admission_.context,sync_,remap_,registry_epoch_,gen))return reject();
  reply.channel=std::string(complete);reply.registry_ack=true;pending_reply_=reply;ack_pending_=true;
  return FabricPayloadResult767::handled;
 }
 for(const auto& m:modules_)if(m.channel.id==channel){
  if(!channels_.can_receive(gen,phase,channel)||n>m.max_payload||!m.decode||!m.decode(m.user,phase,data,n))return reject();
  return FabricPayloadResult767::handled;
 }
 return FabricPayloadResult767::ignored;
}
bool FabricSession767::reply_sent(uint64_t gen,const FabricReply767& reply,bool sent){
 if(!gen||gen!=connection_)return false;
 if(!active(gen)||pending_reply_.channel.empty()||reply.channel!=pending_reply_.channel||reply.registry_ack!=pending_reply_.registry_ack||reply.bytes!=pending_reply_.bytes||!sent){reject();return false;}
 pending_reply_={};if(reply.registry_ack){if(!ack_pending_||!remap_.ready(registry_epoch_)){reject();return false;}ack_pending_=false;ack_sent_=true;}
 return true;
}
bool FabricSession767::configuration_ready(uint64_t gen)const{
 return active(gen)&&ack_sent_&&!ack_pending_&&pending_reply_.channel.empty()&&remap_.ready(registry_epoch_)&&channels_.missing_required(gen,FabricPhase767::configuration).empty();
}
bool FabricSession767::send_permitted(uint64_t gen,FabricPhase767 phase,std::string_view module,std::string_view channel,size_t n)const{
 if(n>32767||!active(gen)||(phase==FabricPhase767::play&&!ack_sent_)||phase!=phase_||!channels_.can_send(gen,phase,channel))return false;
 for(const auto& m:modules_)if(m.module==module&&m.channel.id==channel&&n<=m.max_payload)return true;
 return false;
}
}
