#include "fabric_channels_767.hpp"
#include <algorithm>
namespace mc { namespace {
bool id(std::string_view s){
 if(s.empty()||s.size()>256)return false;
 auto colon=s.find(':');if(colon==s.npos||colon==0||colon+1==s.size()||s.find(':',colon+1)!=s.npos)return false;
 for(size_t i=0;i<s.size();i++){char c=s[i];if(i==colon)continue;if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.'||(i>colon&&c=='/')))return false;}return true;
}
bool reserved(std::string_view s){return s=="minecraft:register"||s=="minecraft:unregister"||s=="minecraft:brand";}
}
void FabricChannels767::clear(){generation_=0;phase_=FabricPhase767::configuration;received_register_=advertised_=false;peer_.clear();local_.clear();}
bool FabricChannels767::begin(uint64_t gen,const std::vector<FabricChannel767>& local){
 if(!gen||local.size()>channel_cap)return false;
 std::set<std::string> names;
 for(auto& c:local)if(!id(c.id)||reserved(c.id)||!c.phases||(c.phases&~3)||(!c.receive&&!c.send)||(c.required_peer&&!c.send)||!names.insert(c.id).second)return false;
 clear();generation_=gen;local_=local;return true;
}
bool FabricChannels767::valid(uint64_t gen,FabricPhase767 p)const{return gen&&gen==generation_&&p==phase_;}
bool FabricChannels767::phase(uint64_t gen,FabricPhase767 p){
 if(!gen||gen!=generation_||(p!=FabricPhase767::configuration&&p!=FabricPhase767::play))return false;
 if(p!=phase_){phase_=p;peer_.clear();received_register_=advertised_=false;}return true;
}
bool FabricChannels767::peer_registration(uint64_t gen,FabricPhase767 p,bool add,const uint8_t* bytes,size_t size){
 if(!valid(gen,p)||!bytes||!size||size>registration_cap)return false;
 auto next=peer_;size_t pos=0,rows=0;
 while(pos<size){size_t end=pos;while(end<size&&bytes[end])++end;
  if(end==pos||end-pos>256||++rows>channel_cap)return false;
  std::string name(reinterpret_cast<const char*>(bytes+pos),end-pos);
  if(!id(name))return false;
  // Fabric peer lists can repeat registrations. Never grant local authority.
  if(add)next.insert(name);else next.erase(name);
  if(next.size()>channel_cap)return false;
  if(end==size){pos=end;break;}
  pos=end+1;if(pos==size)return false;
 }
 peer_=std::move(next);if(add)received_register_=true;return true;
}
bool FabricChannels767::initial_advertisement(uint64_t gen,FabricPhase767 p,std::vector<uint8_t>& out){
 if(!valid(gen,p)||(p==FabricPhase767::configuration&&!received_register_)||advertised_)return false;
 std::vector<uint8_t> next;
 for(const auto& c:local_)if(c.receive&&(c.phases&uint8_t(p))){if(!next.empty())next.push_back(0);next.insert(next.end(),c.id.begin(),c.id.end());if(next.size()>32767)return false;}
 if(next.empty())return false;
 out=std::move(next);advertised_=true;return true;
}
bool FabricChannels767::can_send(uint64_t gen,FabricPhase767 p,std::string_view channel)const{
 if(!valid(gen,p)||peer_.find(channel)==peer_.end())return false;
 return std::any_of(local_.begin(),local_.end(),[&](const auto& c){return c.id==channel&&c.send&&(c.phases&uint8_t(p));});
}
bool FabricChannels767::can_receive(uint64_t gen,FabricPhase767 p,std::string_view channel)const{
 if(!valid(gen,p)||!advertised_)return false;
 return std::any_of(local_.begin(),local_.end(),[&](const auto& c){return c.id==channel&&c.receive&&(c.phases&uint8_t(p));});
}
std::vector<std::string> FabricChannels767::missing_required(uint64_t gen,FabricPhase767 p)const{
 std::vector<std::string> out;if(!valid(gen,p))return out;
 for(const auto& c:local_)if(c.required_peer&&(c.phases&uint8_t(p))&&!can_send(gen,p,c.id))out.push_back(c.id);
 return out;
}
}
