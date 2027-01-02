#pragma once
#include "gameplay.hpp"
#include <array>
namespace mc {
// Explicitly reviewed stable state geometry observed through authorized local
// public APIs. Unknown/context-dependent state stays conservative solid.
class VanillaCollision {
public:
    bool load(const uint8_t*,size_t,uint32_t protocol,const std::array<uint8_t,32>& source_digest);
    BlockCell classify(uint32_t state,bool loaded=true)const;
    size_t collision(uint32_t state,Box*,size_t cap)const;
    size_t selection(uint32_t state,Box*,size_t cap)const;
    size_t count()const{return mapping_.empty()?rows_.size():known_;}
    size_t storage_bytes()const{return rows_.size()*sizeof(Row)+boxes_.size()*sizeof(Packed)+mapping_.size()*sizeof(uint16_t);}
private:
    struct Row{uint32_t state,start;float friction,water;uint8_t coll,select,climb;};
    struct Packed{uint16_t v[6];};
    std::vector<Row> rows_;std::vector<Packed> boxes_;std::vector<uint16_t> mapping_;size_t known_=0;bool exact779_=false;
    const Row* find(uint32_t state)const;
    size_t decode(size_t first,size_t count,Box*,size_t cap)const;
};
}
