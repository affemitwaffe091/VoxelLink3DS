#pragma once
#include <array>
#include <bitset>
#include <cstddef>
#include <cstdint>
#include <vector>
namespace mc {
constexpr size_t map_visual_pixels=128*128;
struct MapVisualPixels {
 std::array<uint8_t,map_visual_pixels*4> rgba{};
 std::bitset<map_visual_pixels> known;
 size_t opaque=0,transparent=0,invalid=0;
};
// Matching 26.4 factual base RGB and shade multipliers. Unassigned base
// colors refuse; base0 is known transparent. Unknown pixels stay transparent
// and retain a separate known mask (never fabricated terrain).
bool map_color779(uint8_t packed,std::array<uint8_t,4>& rgba) noexcept;
void build_map_visual779(const std::array<uint8_t,map_visual_pixels>&,const std::bitset<map_visual_pixels>&,MapVisualPixels&) noexcept;
// Exact signed map-coordinate projection, no assumed marker icon semantics.
bool map_marker_position779(int x,int y,unsigned rotation,float& pixel_x,float& pixel_y) noexcept;
struct MapSpriteView {const uint8_t* rgba=nullptr;size_t bytes=0;unsigned width=0,height=0;};
struct MapVisualMarker {uint32_t type=0;int x=0,y=0;unsigned rotation=0;};
struct MapPresentedPixels {std::array<uint8_t,map_visual_pixels*4> rgba{};size_t markers=0,unsupported_markers=0;};
using MapBackgroundLookup=bool(*)(bool checker,MapSpriteView&,const void*);
using MapDecorationLookup=bool(*)(uint32_t exact_type,MapSpriteView&,const void*);
// Presentation only; raw observed terrain and known mask remain unchanged.
// Background/checker and marker textures are optional authorized local art.
void compose_map_presentation779(const MapVisualPixels&,const std::vector<MapVisualMarker>&,
                                  MapPresentedPixels&,MapBackgroundLookup=nullptr,MapDecorationLookup=nullptr,const void* context=nullptr) noexcept;
}
