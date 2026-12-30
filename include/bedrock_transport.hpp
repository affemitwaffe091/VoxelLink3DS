#pragma once
#include "bedrock_packets.hpp"
namespace mc {
// Bounded offline serializer; transport/login negotiation intentionally absent.
struct BedrockPacketView {uint16_t id=0;uint8_t sender=0,target=0;const uint8_t* body=nullptr;size_t size=0;};
bool encode_bedrock_batch(const BedrockPacketView*,size_t count,bool deflate,std::vector<uint8_t>& out);
// One byte-aligned nonfragmented reliable-ordered frame in one 0x84 datagram,
// local fixture subset only. No ACK/NAK, retransmission, split assembly or handshake.
constexpr size_t rak_local_datagram_cap=1500;
struct RakLocalFrame {uint32_t datagram=0,reliable=0,order=0;uint8_t channel=0;std::vector<uint8_t> payload;};
bool encode_rak_local(const RakLocalFrame&,std::vector<uint8_t>& out);
bool decode_rak_local(const uint8_t*,size_t,RakLocalFrame& out);
// In-order local fixture admission: no pretend connected protocol.
class RakLocalOrder {
    uint32_t datagram_=0,reliable_=0,order_=0;
public:
    bool accept(const RakLocalFrame&);
};
}
