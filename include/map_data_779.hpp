#pragma once
#include "wire.hpp"
#include <array>
#include <bitset>
#include <map>
#include <string>
namespace mc {
struct MapMark779 {uint32_t type=0;int8_t x=0,y=0;uint8_t rotation=0;std::string label;};
struct MapUpdate779 {
    uint32_t id=0;uint8_t scale=0;bool locked=false,decorations_present=false;
    std::vector<MapMark779> decorations;
    uint8_t x=0,y=0,width=0,height=0;Bytes colors;
};
using MapLabelReader779=bool(*)(const Bytes&,size_t&,std::string&);
bool decode_map_update779(const Bytes&,MapUpdate779&,MapLabelReader779,uint32_t protocol=779);
struct MapImage779 {
    uint8_t scale=0;bool locked=false,decorations_known=false;uint64_t revision=0;
    std::array<uint8_t,128*128> colors{};std::bitset<128*128> known;
    std::vector<MapMark779> decorations;
};
class MapCache779 {
public:
    bool apply(const MapUpdate779&);
    const MapImage779* find(uint32_t id)const{auto it=maps_.find(id);return it==maps_.end()?nullptr:&it->second;}
    void clear(){maps_.clear();}
    size_t size()const{return maps_.size();}
private:
    uint64_t revision_=0;std::map<uint32_t,MapImage779> maps_;
};
}
