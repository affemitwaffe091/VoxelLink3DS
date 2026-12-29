#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

namespace mc {
struct AtlasRect {
    unsigned x=0,y=0,size=0; // top-left CPU texel origin, excludes gutter
    float u0=0,v0=0,u1=0,v1=0; // half-texel inset, top-left V origin
};
// Bounded CPU-side RGBA8 row-major atlas. PICA texture upload/layout and
// shader UV origin conversion belong to the renderer. Gutter copies edges
// rather than mixing adjacent tiles; no asset ownership assumptions.
class TextureAtlas {
public:
    bool initialize(unsigned side=256,unsigned tile=16);
    bool insert(std::uint32_t id,const std::uint8_t* rgba,std::size_t bytes);
    bool find(std::uint32_t id,AtlasRect& rect) const noexcept;
    unsigned side() const noexcept {return side_;}
    unsigned tile_size() const noexcept {return tile_;}
    std::size_t capacity() const noexcept {return std::size_t(grid_)*grid_;}
    std::size_t count() const noexcept {return slots_.size();}
    const std::vector<std::uint8_t>& pixels() const noexcept {return pixels_;}
private:
    struct Slot {std::uint32_t id; AtlasRect rect;};
    unsigned side_=0,tile_=0,pitch_=0,grid_=0;
    std::vector<Slot> slots_;
    std::vector<std::uint8_t> pixels_;
};
// Independent diagnostic artwork, not a reconstruction of copyrighted game
// textures. Deterministic state/face pattern useful before resource-pack import.
std::vector<std::uint8_t> diagnostic_tile(std::uint32_t id,unsigned size=16);
}
