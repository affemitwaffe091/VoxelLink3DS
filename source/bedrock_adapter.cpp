#include "bedrock_adapter.hpp"
#include <algorithm>
namespace mc {
bool BedrockWorldAdapter::configure(uint32_t protocol,uint64_t session,const BedrockStateMap* entries,size_t count) {
    if(protocol!=bedrock_research_protocol||!session||session<=last_session_||!entries||!count||count>bedrock_max_runtime_ids)return false;
    std::vector<BedrockStateMap> next(entries,entries+count);
    std::sort(next.begin(),next.end(),[](auto a,auto b){return a.runtime<b.runtime;});
    for(size_t i=1;i<next.size();++i)if(next[i-1].runtime==next[i].runtime)return false;
    entries_.swap(next);session_=last_session_=session;return true;
}
void BedrockWorldAdapter::clear(){entries_.clear();session_=0;}
bool BedrockWorldAdapter::resolve(uint64_t session,uint32_t runtime,BlockState& out)const {
    if(!session||session!=session_)return false;
    auto it=std::lower_bound(entries_.begin(),entries_.end(),runtime,[](const BedrockStateMap& e,uint32_t id){return e.runtime<id;});
    if(it==entries_.end()||it->runtime!=runtime)return false;
    out=it->state;return true;
}
bool BedrockWorldAdapter::put_section(World& world,uint64_t session,SectionPos pos,DecodedOrder order,unsigned layers,
                     const uint32_t* palette,size_t palette_size,const uint16_t* indices,size_t count)const {
    if(!session||session!=session_||layers!=1||!palette||!palette_size||palette_size>SECTION_VOLUME||
       !indices||count!=SECTION_VOLUME||!World::valid_position(pos)||
       (order!=DecodedOrder::xyz_y_fastest&&order!=DecodedOrder::yzx_x_fastest))return false;
    std::vector<BlockState> mapped(palette_size);
    for(size_t i=0;i<palette_size;++i)if(!resolve(session,palette[i],mapped[i]))return false;
    std::vector<BlockState> converted(SECTION_VOLUME);
    for(unsigned y=0;y<16;++y)for(unsigned z=0;z<16;++z)for(unsigned x=0;x<16;++x) {
        size_t dest=section_index(x,y,z);
        size_t src=order==DecodedOrder::xyz_y_fastest?(x*16u+z)*16u+y:dest;
        if(indices[src]>=palette_size)return false;
        converted[dest]=mapped[indices[src]];
    }
    return world.put_section(pos,converted.data());
}
bool BedrockWorldAdapter::update(World& world,uint64_t session,int32_t x,int32_t y,int32_t z,uint32_t runtime,unsigned layer)const {
    BlockState state=0;
    return layer==0&&resolve(session,runtime,state)&&world.set_block(x,y,z,state);
}
}
