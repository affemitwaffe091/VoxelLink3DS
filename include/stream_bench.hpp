#pragma once
#include "world.hpp"
#include <vector>
namespace mc {
// A deterministic local synthetic streaming workload. No network or original game assets.
class StreamBench {
public:
    void reset() { tick_=0; inserted_=retired_=refused_=0; }
    bool advance(World& world,std::vector<SectionPos>& changed);
    unsigned tick() const{return tick_;}
    unsigned inserted()const{return inserted_;}
    unsigned retired()const{return retired_;}
    unsigned refused()const{return refused_;}
    double camera_x()const{return 8.+tick_*.5;}
private:
    unsigned tick_=0,inserted_=0,retired_=0,refused_=0;
};
}
