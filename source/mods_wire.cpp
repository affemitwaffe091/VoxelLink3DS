#include "mods_wire.hpp"
namespace mc {
ModDispatch dispatch_mod_payload(const ChannelRegistry& channels,ModPhase phase,const Bytes& payload) {
    if(payload.size()>mod_max_payload+mod_max_id+5) return ModDispatch::rejected;
    size_t pos=0;
    uint32_t len=0;
    if(get_var(payload,pos,len)!=Read::ok||!len||len>mod_max_id||len>payload.size()-pos)
        return ModDispatch::rejected;
    std::string_view id(reinterpret_cast<const char*>(payload.data()+pos),len);
    pos+=len;
    return channels.dispatch(id,phase,payload.data()+pos,payload.size()-pos);
}
}

#include <set>
namespace mc {
namespace {
bool take_string(const Bytes& p,size_t& pos,std::string& out,size_t cap) {
    uint32_t n=0;
    if(get_var(p,pos,n)!=Read::ok||n>cap||n>p.size()-pos)return false;
    out.assign(p.begin()+pos,p.begin()+pos+n);
    pos+=n;
    return true;
}
bool safe_display(std::string_view s) {
    // Strict UTF-8 scalar values; no C0 controls, DEL, surrogates, overlongs,
    // or bidi formatting controls. Suitable for bounded diagnostics.
    for(size_t i=0;i<s.size();) {
        auto a=static_cast<uint8_t>(s[i++]);
        uint32_t code=a, min=0;
        unsigned rest=0;
        if(a>=0xc2&&a<=0xdf){code=a&31u;rest=1;min=0x80;}
        else if(a>=0xe0&&a<=0xef){code=a&15u;rest=2;min=0x800;}
        else if(a>=0xf0&&a<=0xf4){code=a&7u;rest=3;min=0x10000;}
        else if(a>=0x80)return false;
        if(rest>s.size()-i)return false;
        while(rest--) {
            auto b=static_cast<uint8_t>(s[i++]);
            if((b&0xc0u)!=0x80u)return false;
            code=(code<<6)|(b&63u);
        }
        if(code<min||code>0x10ffffu||(code>=0xd800u&&code<=0xdfffu)||
           code<32u||(code>=0x7fu&&code<=0x9fu)||(code>=0x202au&&code<=0x202eu)||
           (code>=0x2066u&&code<=0x2069u))return false;
    }
    return true;
}
}
FabricRequestRead decode_fabric_protocol_request(const Bytes& p,FabricProtocolRequest& out) {
    if(p.size()>mod_max_payload)return FabricRequestRead::malformed;
    size_t pos=0;
    std::string channel;
    if(!take_string(p,pos,channel,mod_max_id)||!valid_mod_id(channel))return FabricRequestRead::malformed;
    if(channel!="fabric:mod_protocol/request/v1")return FabricRequestRead::unrelated;
    uint32_t count=0;
    if(get_var(p,pos,count)!=Read::ok||count>2048||count>(p.size()-pos)/4)
        return FabricRequestRead::malformed;
    FabricProtocolRequest tmp;
    tmp.offers.reserve(count);
    std::set<std::string> seen;
    for(uint32_t i=0;i<count;++i) {
        FabricProtocolOffer offer;
        if(!take_string(p,pos,offer.id,mod_max_id)||!valid_mod_id(offer.id)||
           !take_string(p,pos,offer.name,256)||!safe_display(offer.name)||
           !take_string(p,pos,offer.version,128)||!safe_display(offer.version)||
           !take_string(p,pos,offer.requirement,256)||!safe_display(offer.requirement)||
           !seen.insert(offer.id).second)return FabricRequestRead::malformed;
        tmp.offers.push_back(std::move(offer));
    }
    if(p.size()-pos!=1||p[pos]>1)return FabricRequestRead::malformed;
    tmp.disconnect_on_missing=p[pos]==1;
    out=std::move(tmp);
    return FabricRequestRead::valid;
}
}
