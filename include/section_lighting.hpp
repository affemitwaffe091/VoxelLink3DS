#pragma once
#include "world.hpp"
#include <array>
namespace mc {
constexpr size_t light_nibbles=2048,biome_cells=SECTION_VOLUME;
enum class LightKind:uint8_t { absent,zero,data };
struct LightPlanePatch {LightKind kind=LightKind::absent;std::vector<uint8_t> bytes;};
struct SectionLightPatch {LightPlanePatch sky,block;};
// 779 wire transmits resolved per-block biomes, not the 4^3 noise lattice.
using SectionBiomes=Section;
// Packed bits sky 0..3, block 4..7, known sky bit8, known block bit9.
// Snapshot coordinates local [-1,16] incl border, same Y/Z/X as MeshSnapshot.
struct SectionLightSnapshot {SectionPos pos{};std::vector<uint16_t> cells;SectionBiomes biomes{};bool has_biomes=false;
    bool valid()const{return cells.size()==18u*18u*18u;}};
float face_light(const SectionLightSnapshot&,int x,int y,int z,int axis,int dir);
// Fraction of daytime face brightness attributable to sky rather than block
// light. 0..256; unknown and block-lit faces remain unchanged at night.
uint16_t face_sky_loss(const SectionLightSnapshot&,int x,int y,int z,int axis,int dir);
// Single owner; mutable store never accessed by worker. Snapshots immutable.
class WorldLighting {
    struct Plane {int8_t uniform=-1;std::vector<uint8_t> bytes;}; // -1 unknown or nonuniform
    struct Record {Plane sky,block;bool has_biome=false;SectionBiomes biomes{};};
    std::map<SectionPos,Record> records_;
    size_t bytes_=0,budget_,max_sections_;
    static size_t charge(const Record&);
    static int value(const Plane&,size_t);
public:
    explicit WorldLighting(size_t budget=24u*1024u*1024u,size_t max_sections=8192):budget_(budget),max_sections_(max_sections){}
    // Patches include minimum world section-1 and maximum+1 boundary sections.
    // Absent masks retain prior state. Explicit zero sets known darkness.
    bool apply_column(int32_t x,int32_t z,int32_t base_y,const std::vector<SectionLightPatch>&,std::vector<SectionPos>& changed);
    bool set_biomes(SectionPos,const SectionBiomes&,bool& changed);
    bool erase_biomes(SectionPos);
    // Same packed known-channel semantics as immutable snapshot, no allocation.
    uint16_t sample(int32_t x,int32_t y,int32_t z)const;
    bool biome(SectionPos,unsigned x,unsigned y,unsigned z,uint32_t& id)const;
    SectionLightSnapshot snapshot(SectionPos)const;
    // Explicit confirmed change in a light emitter: affected known block
    // planes become unknown, never fabricated zero. Sky/biomes unchanged.
    // Conservative whole-section invalidation over bounded Manhattan radius.
    bool invalidate_block_light(int32_t x,int32_t y,int32_t z,unsigned radius,std::vector<SectionPos>& changed);
    void erase_column(int32_t x,int32_t z,std::vector<SectionPos>* invalidated=nullptr);
    void clear(){records_.clear();bytes_=0;}
    size_t bytes()const{return bytes_;}
    size_t sections()const{return records_.size();}
};
}
