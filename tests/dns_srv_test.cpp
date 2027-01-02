#include "dns_srv.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
static void word(std::vector<uint8_t>& b,uint16_t v){b.push_back(v>>8);b.push_back(v&255);}
static void answer(std::vector<uint8_t>& b,uint16_t priority,uint16_t weight,uint16_t port,const std::string& label){
    b.insert(b.end(),{0xc0,0x0c,0,33,0,1,0,0,0,60});
    word(b,6+(label.empty()?1:1+label.size()+2));word(b,priority);word(b,weight);word(b,port);
    if(label.empty())b.push_back(0);
    else{b.push_back(label.size());b.insert(b.end(),label.begin(),label.end());b.insert(b.end(),{0xc0,0x1c});}
}
int main(){
    std::vector<uint8_t> query;assert(build_srv_query("game.example",0x1234,query));
    assert(!build_srv_query("127.0.0.1",1,query));
    query[2]=0x81;query[3]=0x80;query[7]=3;
    // In question DNS name, offset 28 begins game.example; target labels
    // are compressed to that suffix, independently generated wire fixture.
    auto data=query;answer(data,10,1,25567,"a");answer(data,10,3,25568,"b");answer(data,20,20,25569,"c");
    std::vector<SrvRecord> results;assert(parse_srv_response(data,"game.example",0x1234,results)==SrvResult::found&&results.size()==3);
    Endpoint chosen;assert(choose_srv(results,0,chosen)&&chosen.host=="a.game.example"&&chosen.port==25567);
    assert(choose_srv(results,2,chosen)&&chosen.host=="b.game.example"&&chosen.port==25568);
    assert(parse_srv_response(data,"game.example",1,results)==SrvResult::malformed&&results.empty());
    auto truncated=data;truncated.pop_back();assert(parse_srv_response(truncated,"game.example",0x1234,results)==SrvResult::malformed);
    data=query;data[7]=1;answer(data,0,0,0,"");assert(parse_srv_response(data,"game.example",0x1234,results)==SrvResult::refused);
    data=query;data[7]=0;assert(parse_srv_response(data,"game.example",0x1234,results)==SrvResult::absent);
    data[2]|=2;assert(parse_srv_response(data,"game.example",0x1234,results)==SrvResult::malformed);
    Endpoint omitted,explicit_default;assert(parse_endpoint("game.example",omitted)&&!omitted.explicit_port&&endpoint_text(omitted)=="game.example");
    assert(parse_endpoint("game.example:25565",explicit_default)&&explicit_default.explicit_port&&endpoint_text(explicit_default)=="game.example:25565");
    assert(resolve_minecraft_srv(explicit_default,chosen)==SrvResult::absent&&chosen.host==explicit_default.host);
    std::puts("PASS bounded SRV query/compression, priority/weight, explicit port and unavailable/truncated cases");
}
