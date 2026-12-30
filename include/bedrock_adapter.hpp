#pragma once
#include "world.hpp"
#include <vector>
namespace mc {
// Offline bridge for already validated decoded inputs. No packet parser,
// transport or authentication implied. Runtime IDs never enter World directly.
constexpr uint32_t bedrock_research_protocol=2259;
constexpr size_t bedrock_max_runtime_ids=65536;
struct BedrockStateMap {uint32_t runtime;BlockState state;};
enum class DecodedOrder:uint8_t { xyz_y_fastest, yzx_x_fastest };
class BedrockWorldAdapter {
    std::vector<BedrockStateMap> entries_;
    uint64_t session_=0,last_session_=0;
public:
    // The caller must allocate a fresh World for each monotonically increasing session/dimension.
    // Mapping is explicit, never inferred from matching numeric ids.
    bool configure(uint32_t protocol,uint64_t session,const BedrockStateMap* entries,size_t count);
    void clear();
    uint64_t session()const noexcept{return session_;}
    bool resolve(uint64_t session,uint32_t runtime,BlockState& out)const;
    // Already unpacked palette indices, exactly one layer. Missing mappings,
    // extra layers, invalid ordering or stale session fail without mutation.
    bool put_section(World&,uint64_t session,SectionPos,DecodedOrder,unsigned layers,
                     const uint32_t* palette,size_t palette_size,const uint16_t* indices,size_t count)const;
    bool update(World&,uint64_t session,int32_t x,int32_t y,int32_t z,uint32_t runtime,unsigned layer)const;
};
}
