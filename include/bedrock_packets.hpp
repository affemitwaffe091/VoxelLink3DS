#pragma once
#include "bedrock_adapter.hpp"
#include <array>
namespace mc {
// Already transport-delivered/decrypted batch; 0=raw deflate, 255=none.
// Not a live RakNet, compression negotiation or authentication implementation.
constexpr size_t bedrock_batch_cap=512*1024,bedrock_frame_cap=256*1024,bedrock_frame_count=128;
struct BedrockFrame {uint16_t id=0;uint8_t sender=0,target=0;size_t offset=0,size=0;};
struct BedrockBatch {std::vector<uint8_t> bytes;std::vector<BedrockFrame> frames;};
bool decode_bedrock_batch(const uint8_t*,size_t,BedrockBatch&);
struct BedrockBlockUpdate {int32_t x=0,y=0,z=0;uint32_t runtime=0,flags=0,layer=0;};
bool decode_bedrock_update(const BedrockBatch&,size_t index,BedrockBlockUpdate&);
bool apply_bedrock_update(World&,const BedrockWorldAdapter&,uint64_t session,const BedrockBlockUpdate&);
struct BedrockActorMove {uint64_t runtime=0;uint8_t flags=0;std::array<float,3> position{};std::array<uint8_t,3> raw_rotation{};};
// Raw rotation order/flag semantics deliberately retained pending matched schema
// verification. Do not silently map these bytes to gameplay yaw/pitch.
bool decode_bedrock_actor_move(const BedrockBatch&,size_t index,BedrockActorMove&);
}
