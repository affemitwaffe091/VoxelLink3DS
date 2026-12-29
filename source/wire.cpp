#include "wire.hpp"
namespace mc {
void put_var(Bytes& b, uint32_t v) {
    do { uint8_t c=v&127; v>>=7; b.push_back(c|(v?128:0)); } while(v);
}
Read get_var(const Bytes& b, size_t& pos, uint32_t& v) {
    size_t p=pos; uint32_t n=0;
    for(unsigned i=0;i<5;i++){
        if(p>=b.size()) return Read::incomplete;
        uint8_t c=b[p++];
        if(i==4 && (c&0xf0)) return Read::invalid;
        n|=uint32_t(c&127)<<(7*i);
        if(!(c&128)){pos=p;v=n;return Read::ok;}
    }
    return Read::invalid;
}
bool put_string(Bytes& b,const std::string& s,size_t limit){
    if(s.size()>limit || s.size()>max_frame) return false;
    put_var(b,static_cast<uint32_t>(s.size())); b.insert(b.end(),s.begin(),s.end()); return true;
}
Bytes frame(uint32_t id,const Bytes& payload){
    Bytes body; put_var(body,id);
    if(payload.size()>max_frame-body.size()) return {};
    body.insert(body.end(),payload.begin(),payload.end());
    Bytes out;put_var(out,static_cast<uint32_t>(body.size()));out.insert(out.end(),body.begin(),body.end());return out;
}
Read take_frame(const Bytes& b,size_t& pos,uint32_t& id,Bytes& payload){
    size_t p=pos;uint32_t len=0;auto r=get_var(b,p,len);if(r!=Read::ok)return r;
    if(!len||len>max_frame)return Read::invalid;
    if(len>b.size()-p)return Read::incomplete;
    size_t end=p+len;
    Bytes body(b.begin()+p,b.begin()+end);
    size_t q=0;uint32_t packet=0;
    if(get_var(body,q,packet)!=Read::ok || packet>0x7fffffff)return Read::invalid;
    payload.assign(body.begin()+q,body.end());id=packet;pos=end;return Read::ok;
}
Bytes status_handshake(uint32_t version,const std::string& host,uint16_t port){
    Bytes b;put_var(b,version);
    if(host.empty()||!put_string(b,host,255))return {};
    b.push_back(port>>8);b.push_back(port&255);put_var(b,1);
    auto out=frame(0,b);auto req=frame(0,{});
    out.insert(out.end(),req.begin(),req.end());return out;
}
}
