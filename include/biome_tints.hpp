#pragma once
#include "section_lighting.hpp"
#include "mods.hpp"
#include <array>
namespace mc {
enum class BiomeTintKind:uint8_t {none=0,grass=1,water=2,foliage=3,dry_foliage=4,sky=5,fog=6,water_fog=7};
using BiomeRGB=std::array<uint8_t,3>;
struct BiomeEnvironment {
    BiomeRGB sky{},fog{},water_fog{};
    bool known_sky=false,known_fog=false,known_water_fog=false;
};
class BiomeTintTable {
    struct Colors {std::array<uint32_t,7> rgb{};};
    std::map<std::string,Colors,std::less<>> named_;
    std::map<uint32_t,Colors> bound_;
    uint64_t generation_=0;
public:
    bool load(std::istream&,uint32_t expected_protocol);
    // Only for a locally verified matching vanilla data set. Never infer
    // custom server biome effects from the name of a vanilla biome.
    bool bind(const ModRegistry&,bool verified_matching_vanilla);
    bool color(uint32_t biome,BiomeTintKind kind,BiomeRGB& out)const{
    unsigned k=unsigned(kind);if(k<1||k>7)return false;
    auto it=bound_.find(biome);if(it==bound_.end())return false;
    uint32_t c=it->second.rgb[k-1];if(c>=0x1000000u)return false;
    out={uint8_t(c>>16),uint8_t(c>>8),uint8_t(c)};return true;
}
bool color(const SectionLightSnapshot& s,int x,int y,int z,BiomeTintKind kind,BiomeRGB& out)const{
    if(!s.has_biomes||x<0||x>=16||y<0||y>=16||z<0||z>=16)return false;
    return color(s.biomes.get(unsigned(x),unsigned(y),unsigned(z)),kind,out);
}
    // Raw known local biome attributes only, not dimension/default blending,
    // day/night attenuation or fog distance. No snapshot allocation needed.
    BiomeEnvironment environment(const WorldLighting&,int32_t x,int32_t y,int32_t z)const;

    size_t names()const{return named_.size();}
    size_t bindings()const{return bound_.size();}
    uint64_t generation()const{return generation_;}
};
}
