#pragma once
#include "world.hpp"
#include <array>
namespace mc {
using OpaqueFullCube = bool(*)(BlockState,void*);
struct ConnectivityResult {
    // All loaded sections conservatively reachable through open faces; no
    // geometric frustum or mesh budget applied. Sorted by SectionPos.
    std::vector<SectionPos> sections;
    size_t loaded_candidates=0, culled=0, rebuilt=0, unknown=0, visited_voxels=0;
    size_t working_bytes=0, retained_bytes_estimate=0;
};
class SectionConnectivity {
public:
    explicit SectionConnectivity(size_t max_cached=8192):max_cached_(max_cached){}
    void invalidate(SectionPos p){cache_.erase(p);}
    void erase(SectionPos p){invalidate(p);}
    void clear(){cache_.clear();region_valid_=false;}
    // Caller must invalidate each changed/replaced/retired section before query.
    // Unknown state, partial geometry, transparency => predicate false.
    // Camera section is fully open (conservative), bounds max radius8/y24.
    ConnectivityResult visible(const World&,SectionPos center,unsigned radius,unsigned vertical,
                               OpaqueFullCube,void*,size_t build_budget=2);
    size_t cached()const{return cache_.size();}
private:
    struct Links{std::array<uint8_t,6> through{};};
    Links build(const Section&,OpaqueFullCube,void*,size_t&);
    std::map<SectionPos,Links> cache_;
    size_t max_cached_;
    OpaqueFullCube opaque_=nullptr;void* context_=nullptr;
    SectionPos last_center_{};unsigned last_radius_=0,last_vertical_=0;bool region_valid_=false;
    std::vector<uint8_t> marks_;
    std::vector<uint16_t> flood_;
};
}
