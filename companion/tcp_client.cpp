#include "tcp_client.hpp"
#include <algorithm>
#include <cstring>
namespace companion {namespace {
constexpr unsigned deadline=1000;
uint32_t read32(const uint8_t*p){return uint32_t(p[0])<<24|uint32_t(p[1])<<16|uint32_t(p[2])<<8|uint32_t(p[3]);}
void put32(uint8_t*p,uint32_t v){p[0]=uint8_t(v>>24);p[1]=uint8_t(v>>16);p[2]=uint8_t(v>>8);p[3]=uint8_t(v);}
void wipe(Digest& d){volatile uint8_t*p=d.data();for(size_t i=0;i<d.size();++i)p[i]=0;}
bool equal(const Digest&a,const Digest&b){volatile uint8_t diff=0;for(size_t i=0;i<a.size();++i)diff=uint8_t(diff|(a[i]^b[i]));return diff==0;}
size_t amount(uint8_t k){switch(k){case 1:return 8;case 2:return 8204;case 3:return 12;case 4:return 20;case 5:return 4;case 7:return 36;case 8:return 0;case 9:return 12;case 10:return 1024;default:return SIZE_MAX;}}
}
void TcpFixtureClient::close(){if(io_.close)io_.close(io_.context);io_={};crypto_={};wipe(tx_);wipe(rx_);wipe(resource_);paired_=resource_pending_=false;in_=out_=last_input_=0;state_=FixtureState{};std::fill(wire_.begin(),wire_.end(),0);}
bool TcpFixtureClient::pair(Stream io,Crypto crypto,const Digest& key){
 close();io_=io;crypto_=crypto;
 if(!io_.read_exact||!io_.write_exact||!io_.close||!crypto_.random||!crypto_.hmac||!crypto_.sha256||std::all_of(key.begin(),key.end(),[](uint8_t v){return !v;}))return fail();
 Digest server{},client{},proof{},response{},expected{};
 auto read=[&](Digest& d){return io_.read_exact(io_.context,d.data(),d.size(),deadline);};
 auto derive=[&](const char* l,Digest& d){std::array<uint8_t,80> body{};size_t n=std::strlen(l);std::memcpy(body.data(),l,n);std::memcpy(body.data()+n,server.data(),32);std::memcpy(body.data()+n+32,client.data(),32);return crypto_.hmac(key,body.data(),n+64,d);};
 bool success=read(server)&&crypto_.random(client.data(),client.size())&&derive("VLC1-client",proof);
 if(success){std::memcpy(wire_.data(),client.data(),32);std::memcpy(wire_.data()+32,proof.data(),32);success=io_.write_exact(io_.context,wire_.data(),64,deadline)&&read(response)&&derive("VLC1-server",expected)&&equal(response,expected)&&derive("VLC1-c2s",tx_)&&derive("VLC1-s2c",rx_);}
 wipe(server);wipe(client);wipe(proof);wipe(response);wipe(expected);std::fill_n(wire_.data(),64,0);
 if(!success)return fail();
 paired_=true;return true;
}
bool TcpFixtureClient::receive(uint8_t& kind){
 kind=0;if(!paired_||state_.closed||in_==UINT32_MAX)return fail();
 auto read=[&](uint8_t*p,size_t n){return io_.read_exact(io_.context,p,n,deadline);};
 if(!read(wire_.data(),9))return fail();
 const auto k=wire_[0];const size_t n=read32(wire_.data()+5);const auto seq=read32(wire_.data()+1);
 if(seq!=in_+1||amount(k)==SIZE_MAX||n!=amount(k)||n>wire_.size()-9)return fail();
 Digest tag{},expected{};if(!read(wire_.data()+9,n)||!read(tag.data(),tag.size())||!crypto_.hmac(rx_,wire_.data(),9+n,expected)||!equal(tag,expected))return fail();
 auto*p=wire_.data()+9;
 if(k==10){Digest hash{};if(!resource_pending_||!crypto_.sha256(p,n,hash)||!equal(hash,resource_))return fail();resource_pending_=false;wipe(resource_);}
 if(k==7){std::copy_n(p+4,32,resource_.begin());resource_pending_=true;}
 if(!state_.apply(k,p,n))return fail();
 if(k==1||k==8){resource_pending_=false;wipe(resource_);last_input_=0;}
 in_=seq;kind=k;
 if(k==8){io_.close(io_.context);io_={};crypto_={};wipe(tx_);wipe(rx_);paired_=false;}
 return true;
}
bool TcpFixtureClient::input(uint32_t tick,uint16_t buttons){
 if(!paired_||!state_.generation||state_.closed||out_==UINT32_MAX||!tick||tick<=last_input_||(buttons&~31u))return fail();
 std::array<uint8_t,49> msg{};msg[0]=6;put32(msg.data()+1,out_+1);put32(msg.data()+5,8);put32(msg.data()+9,tick);msg[13]=uint8_t(buttons>>8);msg[14]=uint8_t(buttons);Digest tag{};
 if(!crypto_.hmac(tx_,msg.data(),17,tag))return fail();
 std::copy(tag.begin(),tag.end(),msg.begin()+17);
 if(!io_.write_exact(io_.context,msg.data(),msg.size(),deadline))return fail();
 ++out_;last_input_=tick;return true;
}
}
