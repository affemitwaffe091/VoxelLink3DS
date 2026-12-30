#pragma once
#include "bedrock_adapter.hpp"
namespace mc {
// Research subset: one isolated v9 runtime-storage payload, not a complete
// LevelChunk/SubChunk packet. Current server wire compatibility unverified.
constexpr size_t bedrock_subchunk_max_payload=32*1024;
struct BedrockDecodedSubchunk {
    std::vector<uint32_t> palette;
    std::vector<uint16_t> indices; // exactly 4096, X/Z/Y (Y fastest)
};
bool decode_bedrock_subchunk_v9(const uint8_t*,size_t,int32_t expected_y,BedrockDecodedSubchunk&);
bool apply_bedrock_subchunk_v9(World&,const BedrockWorldAdapter&,uint64_t session,SectionPos,const uint8_t*,size_t);
}
