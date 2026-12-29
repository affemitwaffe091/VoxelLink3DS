#include "mods_wire.hpp"
#include <cassert>
#include <iostream>
using namespace mc;
static bool consume(void* p,ModPhase phase,const uint8_t* d,size_t n) {
    if(phase!=ModPhase::configuration || n!=2 || d[0]!=3 || d[1]!=4) return false;
    ++*static_cast<int*>(p);
    return true;
}
int main() {
    ChannelRegistry channels;
    int seen=0;
    assert(channels.add({"demo:register","v1",1,2,true,consume,&seen}));
    Bytes message;
    assert(put_string(message,"demo:register",mod_max_id));
    message.insert(message.end(),{3,4});
    // A real custom payload does not imply the mod is negotiated.
    assert(dispatch_mod_payload(channels,ModPhase::configuration,message)==ModDispatch::unsupported);
    assert(channels.negotiate({{"demo:register","v1",1,true}})==ModNegotiation::accepted);
    assert(dispatch_mod_payload(channels,ModPhase::play,message)==ModDispatch::unsupported);
    assert(dispatch_mod_payload(channels,ModPhase::configuration,message)==ModDispatch::handled && seen==1);
    auto long_payload=message;
    long_payload.push_back(5);
    assert(dispatch_mod_payload(channels,ModPhase::configuration,long_payload)==ModDispatch::rejected);
    assert(dispatch_mod_payload(channels,ModPhase::configuration,Bytes{0})==ModDispatch::rejected);
    assert(dispatch_mod_payload(channels,ModPhase::configuration,Bytes{4,'a'})==ModDispatch::rejected);
    assert(dispatch_mod_payload(channels,ModPhase::configuration,Bytes{0x81})==ModDispatch::rejected);
    assert(dispatch_mod_payload(channels,ModPhase::configuration,Bytes{0xff,0xff,0xff,0xff,0xf0})==ModDispatch::rejected);
    channels.clear_peer();
    assert(dispatch_mod_payload(channels,ModPhase::configuration,message)==ModDispatch::unsupported && seen==1);
    // Exact Fabric 26.4 offer shape from upstream protocol codec. These
    // are neutral offers only; no response or compatibility claim.
    FabricProtocolRequest req;
    Bytes offer;
    put_string(offer,"fabric:mod_protocol/request/v1",mod_max_id);
    put_var(offer,2);
    put_string(offer,"mod:required_fixture",mod_max_id);
    put_string(offer,"Neutral required",256);
    put_string(offer,"2.0.0",128);
    put_string(offer,">=2.0.0",256);
    put_string(offer,"mod:optional_fixture",mod_max_id);
    put_string(offer,"Neutral optional",256);
    put_string(offer,"1.0",128);
    put_string(offer,"",256);
    offer.push_back(1);
    assert(decode_fabric_protocol_request(offer,req)==FabricRequestRead::valid);
    assert(req.disconnect_on_missing && req.offers.size()==2 && req.offers[0].requirement==">=2.0.0" && req.offers[1].requirement.empty());
    auto bad=offer;bad.back()=2;
    assert(decode_fabric_protocol_request(bad,req)==FabricRequestRead::malformed && req.offers.size()==2);
    bad=offer;bad.pop_back();
    assert(decode_fabric_protocol_request(bad,req)==FabricRequestRead::malformed);
    bad=offer;bad.push_back(0);
    assert(decode_fabric_protocol_request(bad,req)==FabricRequestRead::malformed);
    assert(decode_fabric_protocol_request(message,req)==FabricRequestRead::unrelated);
    Bytes utf;put_string(utf,"fabric:mod_protocol/request/v1",mod_max_id);put_var(utf,1);
    put_string(utf,"mod:fixture",mod_max_id);put_string(utf,std::string("\xc0\xaf",2),256);
    put_string(utf,"1",128);put_string(utf,"",256);utf.push_back(0);
    assert(decode_fabric_protocol_request(utf,req)==FabricRequestRead::malformed);
    std::cout<<"bounded named payload and Fabric offer diagnostics PASS\n";
}
