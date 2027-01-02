#pragma once
#include "mod_texture.hpp"
#include <array>
#include <istream>
#include <vector>
namespace mc {
// Exact owner-local 26.4 texture sheets projected into immutable 16x16
// atlas tiles; cloud mask retains original RGBA. No remote asset retrieval.
enum class SkyArt : uint8_t {sun,full_moon,waning_gibbous,third_quarter,waning_crescent,new_moon,waxing_crescent,first_quarter,waxing_gibbous,end_sky,rain,snow,end_flash};
struct SkySheet {uint16_t first=0;uint8_t width=0,height=0;};
constexpr size_t sky_art_tile_count=244,sky_cloud_side=256,sky_cloud_bytes=sky_cloud_side*sky_cloud_side*4;
SkySheet sky_sheet(SkyArt) noexcept;
class SkyArtCatalog {
 std::vector<ModTexturePixels> tiles_;std::vector<uint8_t> clouds_;
public:
 bool load(std::istream&,uint32_t expected_protocol);
 const std::vector<ModTexturePixels>& tiles()const noexcept{return tiles_;}
 bool cloud(int64_t x,int64_t z,std::array<uint8_t,4>& rgba)const noexcept;
};
}
