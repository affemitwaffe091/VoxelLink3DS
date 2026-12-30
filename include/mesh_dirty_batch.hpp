#pragma once
#include "world.hpp"
#include <set>
namespace mc {
// Owner-only per-pump batch. True records exact change and all face
// dependencies; false leaves batch unchanged (flush then retry).
class MeshDirtyBatch {
public:
 explicit MeshDirtyBatch(size_t cap=512):cap_(cap){}
 bool section(SectionPos);
 // Enable before using fluid diagonal snapshots; changing with pending work
 // is rejected so prior dependency batches cannot be silently reinterpreted.
 bool set_diagonal(bool on){if(!changed_.empty())return false;diagonal_=on;return true;}
 bool block(int32_t x,int32_t y,int32_t z);
 void clear(){changed_.clear();affected_.clear();raw_=0;}
 const std::set<SectionPos>& changed()const{return changed_;}
 const std::set<SectionPos>& affected()const{return affected_;}
 size_t raw_invalidations()const{return raw_;}
 size_t duplicate_invalidations()const{return raw_-affected_.size();}
private:
 bool record(SectionPos,const SectionPos*,size_t);
 size_t cap_,raw_=0;bool diagonal_=false;std::set<SectionPos> changed_,affected_;
};
}
