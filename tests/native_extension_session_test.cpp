#include "native_extension_session.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
Bytes packet(const std::string& channel,const Bytes& payload){Bytes b;assert(put_string(b,channel,mod_max_id));b.insert(b.end(),payload.begin(),payload.end());return b;}
int main(){
    NativeExtensionSession ext;
    Bytes offer;std::vector<ChannelOffer> list={{native_capability_channel,"1",1,true},{native_notice_channel,"1",2,false},{"example:unknown","1",2,false}};
    assert(encode_native_capabilities(list,offer));ext.begin(5,false);
    assert(ext.receive(5,ModPhase::configuration,packet(native_capability_channel,offer),0).dispatch==ModDispatch::unsupported);
    ext.begin(6,true);
    auto accepted=ext.receive(6,ModPhase::configuration,packet(native_capability_channel,offer),0);
    assert(accepted.dispatch==ModDispatch::handled&&accepted.has_reply&&ext.channels().active().size()==2);
    std::vector<ChannelOffer> reply;assert(decode_native_capability_offer(accepted.reply,reply)&&reply.size()==2);
    Bytes event;put_var(event,1);put_var(event,40);assert(put_string(event,"Native test HUD",80));
    auto msg=packet(native_notice_channel,event);
    assert(ext.receive(6,ModPhase::configuration,msg,101).dispatch==ModDispatch::unsupported);
    assert(ext.receive(6,ModPhase::play,msg,101).dispatch==ModDispatch::handled&&ext.notice(101)=="Native test HUD"&&ext.notice(140)=="Native test HUD"&&ext.notice(141).empty());
    assert(ext.receive(5,ModPhase::play,msg,200).dispatch==ModDispatch::unsupported);
    auto bad=msg;bad.push_back(1);assert(ext.receive(6,ModPhase::play,bad,102).dispatch==ModDispatch::rejected);
    ext.begin(7,true);assert(ext.notice(10).empty()&&ext.channels().active().empty()&&ext.receive(7,ModPhase::play,msg,0).dispatch==ModDispatch::unsupported);
    list.back().required=true;assert(encode_native_capabilities(list,offer));
    assert(ext.receive(7,ModPhase::configuration,packet(native_capability_channel,offer),0).dispatch==ModDispatch::rejected&&ext.diagnostics().negotiation==ModNegotiation::incompatible);
    Bytes fab;put_var(fab,1);assert(put_string(fab,"example:mod",mod_max_id));assert(put_string(fab,"Example Mod",256));assert(put_string(fab,"1.2",128));assert(put_string(fab,">=1.2",256));fab.push_back(1);
    auto result=ext.receive(7,ModPhase::configuration,packet("fabric:mod_protocol/request/v1",fab),0);
    assert(result.dispatch==ModDispatch::unsupported&&!result.has_reply&&ext.diagnostics().fabric_missing==1&&ext.diagnostics().fabric_required);
    puts("Native optional capability negotiation + exact phase, HUD TTL, lifecycle and explicit Fabric unsupported diagnostics PASS");
}
