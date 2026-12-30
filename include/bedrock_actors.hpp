#pragma once
#include "gameplay.hpp"
#include <cstdint>
#include <vector>
namespace mc {
// Neutral decoded actor bridge; caller owns a dedicated Gameplay instance,
// provides authoritative event order and canonical type IDs. Never truncates
// remote 64-bit identifiers to Java's/common 32-bit handles.
class BedrockActorAdapter {
    Gameplay& gameplay_;
    struct Entry {uint64_t runtime;int32_t local;};
    std::vector<Entry> entries_;
    uint64_t session_=0,last_session_=0;
    int64_t next_=1;
public:
    explicit BedrockActorAdapter(Gameplay& gameplay):gameplay_(gameplay){}
    BedrockActorAdapter(const BedrockActorAdapter&)=delete;
    BedrockActorAdapter& operator=(const BedrockActorAdapter&)=delete;
    bool begin(uint64_t session);
    void clear();
    bool local(uint64_t session,uint64_t runtime,int32_t& out)const;
    bool runtime(uint64_t session,int32_t local,uint64_t& out)const;
    bool spawn(uint64_t session,uint64_t runtime,uint32_t canonical_type,Vec3 pos,float yaw,float pitch);
    bool update(uint64_t session,uint64_t runtime,Vec3 pos,float yaw,float pitch);
    bool remove(uint64_t session,uint64_t runtime);
};
}
