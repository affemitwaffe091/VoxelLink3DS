#pragma once
#include "fixture_state.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
namespace companion {
using Digest=std::array<uint8_t,32>;
// Exact bounded connected byte-stream operations; implementations must enforce
// one absolute deadline for the entire call, never retry indefinitely.
struct Stream {
 void* context=nullptr;
 bool (*read_exact)(void*,uint8_t*,size_t,unsigned)=nullptr;
 bool (*write_exact)(void*,const uint8_t*,size_t,unsigned)=nullptr;
 void (*close)(void*)=nullptr;
};
// Random must be platform CSPRNG. No weak fallback or default key.
struct Crypto {
 bool (*random)(uint8_t*,size_t)=nullptr;
 bool (*hmac)(const Digest&,const uint8_t*,size_t,Digest&)=nullptr;
 bool (*sha256)(const uint8_t*,size_t,Digest&)=nullptr;
};
class TcpFixtureClient {
public:
 TcpFixtureClient()=default;
 ~TcpFixtureClient(){close();}
 TcpFixtureClient(const TcpFixtureClient&)=delete;
 TcpFixtureClient& operator=(const TcpFixtureClient&)=delete;
 bool pair(Stream io,Crypto crypto,const Digest& key);
 bool receive(uint8_t& kind);
 bool input(uint32_t tick,uint16_t buttons);
 void close();
 const FixtureState& state()const{return state_;}
 bool paired()const{return paired_;}
 uint32_t accepted_frames()const{return in_;}
private:
 bool fail(){close();return false;}
 Stream io_{};Crypto crypto_{};Digest tx_{},rx_{},resource_{};
 bool paired_=false,resource_pending_=false;uint32_t in_=0,out_=0,last_input_=0;
 FixtureState state_{};
 // Header+maximum known body. Bound allocation independently of peer length.
 std::array<uint8_t,8213> wire_{};
};
Crypto platform_crypto(bool(*random)(uint8_t*,size_t));
}
