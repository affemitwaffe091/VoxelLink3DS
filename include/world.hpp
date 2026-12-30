#pragma once
#include <cstddef>
#include <cstdint>
#include <map>
#include <vector>

namespace mc {
using BlockState = std::uint32_t;
constexpr std::size_t SECTION_VOLUME = 4096;
constexpr std::int32_t SECTION_EDGE = 16;
struct SectionPos {
    std::int32_t x, y, z;
    bool operator<(const SectionPos& rhs) const noexcept {
        if(x != rhs.x) return x < rhs.x;
        if(y != rhs.y) return y < rhs.y;
        return z < rhs.z;
    }
};
constexpr std::size_t section_index(unsigned x,unsigned y,unsigned z) noexcept {
    return (y*16u+z)*16u+x;
}
SectionPos section_position(std::int32_t x,std::int32_t y,std::int32_t z) noexcept;
class Section {
public:
    bool assign(const BlockState* states,std::size_t count=SECTION_VOLUME);
    BlockState get(unsigned x,unsigned y,unsigned z) const noexcept;
    BlockState at(std::size_t i) const noexcept;
    void unpack(BlockState* out) const noexcept;
    // Update an existing palette entry or direct state without reallocating.
    // False means caller must transactionally rebuild or choose another representation.
    bool try_set_existing(std::size_t i,BlockState value) noexcept;
    std::size_t bytes() const noexcept;
    bool same_values(const Section&) const noexcept;
    unsigned bits() const noexcept { return bits_; }
    std::size_t palette_size() const noexcept { return palette_.size(); }
    // Conservative palette summary; stale but unused palette states may make
    // this return false. Direct/unpaletted storage intentionally refuses.
    bool all_palette_states(bool (*predicate)(BlockState,void*),void*) const;
private:
    // Uniform, dynamically packed palette indices, or direct 32-bit states.
    unsigned bits_ = 0;
    BlockState uniform_ = 0;
    std::vector<BlockState> palette_;
    std::vector<std::uint32_t> data_;
};
class World {
public:
    explicit World(std::size_t budget_bytes=24u*1024u*1024u,std::size_t max_sections=2048)
        : budget_(budget_bytes), max_sections_(max_sections) {}
    bool put_section(SectionPos pos,const BlockState* states,std::size_t count=SECTION_VOLUME);
    bool set_block(std::int32_t x,std::int32_t y,std::int32_t z,BlockState value);
    BlockState block(std::int32_t x,std::int32_t y,std::int32_t z) const noexcept;
    const Section* section(SectionPos pos) const noexcept;
    bool has_section(SectionPos pos) const noexcept { return section(pos)!=nullptr; }
    bool erase_section(SectionPos pos) noexcept;
    // Explicit deterministic eviction around a player, not automatic loss on overflow.
    std::size_t evict_outside(SectionPos center,unsigned horizontal,unsigned vertical) noexcept;
    std::size_t bytes() const noexcept { return bytes_; }
    std::size_t section_count() const noexcept { return sections_.size(); }
    const std::map<SectionPos,Section>& sections() const noexcept { return sections_; }
    static bool valid_position(SectionPos pos) noexcept;
private:
    // Includes bounded allowance per tree node and actual vector capacities; estimate,
    // not allocator-instrumented bytes. Scratch meshing/storage is separate.
    static std::size_t charge(const Section& s) noexcept { return s.bytes()+64u; }
    std::size_t budget_, max_sections_, bytes_=0;
    std::map<SectionPos,Section> sections_;
};
}
