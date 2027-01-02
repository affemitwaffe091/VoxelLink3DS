#include "native_extension_session.hpp"
#include <algorithm>
#include <set>
#include <cstring>
namespace mc {
namespace {
constexpr unsigned offer_cap=128;
bool get_string(const Bytes& b,size_t& pos,std::string& out,size_t cap){
    uint32_t n=0;if(get_var(b,pos,n)!=Read::ok||!n||n>cap||n>b.size()-pos)return false;
    out.assign(reinterpret_cast<const char*>(b.data()+pos),n);pos+=n;return true;
}
bool version(const std::string& s){
    return !s.empty()&&s.size()<=64&&std::all_of(s.begin(),s.end(),[](unsigned char c){
        return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='.'||c=='-'||c=='_'||c=='+';
    });
}
bool valid_offer(const ChannelOffer& o){return valid_mod_id(o.id)&&version(o.version)&&o.phases&&o.phases<=3;}
bool raw_payload(const Bytes& b,std::string& channel,Bytes& raw){
    if(b.size()>mod_max_payload+mod_max_id+5)return false;
    size_t pos=0;if(!get_string(b,pos,channel,mod_max_id)||!valid_mod_id(channel)||b.size()-pos>mod_max_payload)return false;
    raw.assign(b.begin()+pos,b.end());return true;
}
}
bool decode_native_capability_offer(const Bytes& b,std::vector<ChannelOffer>& out){
    if(b.size()>65536)return false;
    size_t pos=0;uint32_t schema,n;
    if(get_var(b,pos,schema)!=Read::ok||schema!=1||get_var(b,pos,n)!=Read::ok||n>offer_cap)return false;
    std::vector<ChannelOffer> next;std::set<std::string> seen;
    for(uint32_t i=0;i<n;++i){
        ChannelOffer c{};
        if(!get_string(b,pos,c.id,mod_max_id)||!get_string(b,pos,c.version,64)||b.size()-pos<2)return false;
        c.phases=b[pos++];uint8_t required=b[pos++];
        if(required>1||!valid_offer(c)||!seen.insert(c.id).second)return false;
        c.required=required;next.push_back(std::move(c));
    }
    if(pos!=b.size())return false;
    out.swap(next);return true;
}
bool encode_native_capabilities(const std::vector<ChannelOffer>& offers,Bytes& out){
    if(offers.size()>offer_cap)return false;
    Bytes next;put_var(next,1);put_var(next,uint32_t(offers.size()));std::set<std::string> seen;
    for(auto& c:offers){
        if(!valid_offer(c)||!seen.insert(c.id).second||!put_string(next,c.id,mod_max_id)||!put_string(next,c.version,64))return false;
        next.push_back(c.phases);next.push_back(c.required);
    }
    if(next.size()>65536)return false;
    out.swap(next);return true;
}
bool NativeExtensionSession::cap_handler(void*,ModPhase,const uint8_t*,size_t){return false;} // handled only via receive/negotiation
bool NativeExtensionSession::notice_handler(void* context,ModPhase phase,const uint8_t* data,size_t n){
    if(!context||phase!=ModPhase::play||!data||!n||n>128)return false;
    auto& self=*static_cast<NativeExtensionSession*>(context);Bytes b(data,data+n);size_t pos=0;uint32_t op=0;
    if(get_var(b,pos,op)!=Read::ok)return false;
    if(op==0){if(pos!=n)return false;self.notice_.clear();self.expires_=0;return true;}
    if(op!=1)return false;
    uint32_t ttl=0;std::string text;
    if(get_var(b,pos,ttl)!=Read::ok||!ttl||ttl>1200||!get_string(b,pos,text,80)||pos!=n||
       !std::all_of(text.begin(),text.end(),[](unsigned char c){return c>=32&&c<=126;}))return false;
    // Informational local text only. Never command dispatch, clicks, URLs,
    // shell, account content or game action. Expiry is client tick bounded.
    self.notice_=std::move(text);self.expires_=self.tick_<=UINT64_MAX-ttl?self.tick_+ttl:UINT64_MAX;return true;
}
void NativeExtensionSession::begin(uint64_t gen,bool enabled){
    channels_={};generation_=gen;tick_=expires_=0;notice_.clear();diagnostics_={};negotiated_=false;
    enabled_=gen&&enabled;
    if(enabled_){
        channels_.add({native_capability_channel,"1",uint8_t(ModPhase::configuration),65536,false,cap_handler,this});
        channels_.add({native_notice_channel,"1",uint8_t(ModPhase::play),128,false,notice_handler,this});
    }
}
bool NativeExtensionSession::add_channel(const ChannelSpec& s){
    return enabled_&&!negotiated_&&generation_&&channels_.add(s);
}
NativeExtensionInput NativeExtensionSession::receive(uint64_t gen,ModPhase phase,const Bytes& body,uint64_t tick){
    NativeExtensionInput result;
    if(!generation_||gen!=generation_)return result;
    tick_=tick;std::string channel;Bytes raw;
    if(!raw_payload(body,channel,raw)){result.dispatch=ModDispatch::rejected;return result;}
    if(channel=="fabric:mod_protocol/request/v1"){
        FabricProtocolRequest fabric;
        if(phase!=ModPhase::configuration||decode_fabric_protocol_request(body,fabric)!=FabricRequestRead::valid){result.dispatch=ModDispatch::rejected;return result;}
        // No real Fabric mod implementations have been registered, so no
        // fabricated loader response. Report this explicit requirement only.
        diagnostics_.fabric_offers=uint32_t(fabric.offers.size());
        diagnostics_.fabric_missing=diagnostics_.fabric_offers;
        diagnostics_.fabric_required=fabric.disconnect_on_missing;
        return result;
    }
    if(!enabled_)return result;
    if(channel==native_capability_channel){
        if(phase!=ModPhase::configuration||negotiated_){result.dispatch=ModDispatch::rejected;return result;}
        std::vector<ChannelOffer> offers;
        if(!decode_native_capability_offer(raw,offers)){diagnostics_.negotiation=ModNegotiation::malformed;result.dispatch=ModDispatch::rejected;return result;}
        // A reply channel must itself be explicitly offered and negotiated.
        auto capability=std::find_if(offers.begin(),offers.end(),[](const auto& x){return x.id==native_capability_channel&&x.version=="1"&&x.phases==uint8_t(ModPhase::configuration);});
        if(capability==offers.end()){diagnostics_.negotiation=ModNegotiation::incompatible;result.dispatch=ModDispatch::rejected;return result;}
        diagnostics_.negotiation=channels_.negotiate(offers);
        if(diagnostics_.negotiation!=ModNegotiation::accepted){result.dispatch=ModDispatch::rejected;return result;}
        if(!encode_native_capabilities(channels_.active(),result.reply)){channels_.clear_peer();result.dispatch=ModDispatch::rejected;return result;}
        negotiated_=true;result.has_reply=true;result.dispatch=ModDispatch::handled;return result;
    }
    if(!negotiated_)return result;
    result.dispatch=channels_.dispatch(channel,phase,raw.data(),raw.size());return result;
}
}
