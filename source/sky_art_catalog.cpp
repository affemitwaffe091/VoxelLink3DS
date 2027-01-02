#include "sky_art_catalog.hpp"
#include <cstring>
namespace mc {
SkySheet sky_sheet(SkyArt art) noexcept{
 const unsigned a=unsigned(art);
 if(a<9)return {uint16_t(a*4),2,2};
 if(art==SkyArt::end_sky)return {36,8,8};
 if(art==SkyArt::rain)return {100,4,16};
 if(art==SkyArt::snow)return {164,4,16};
 if(art==SkyArt::end_flash)return {228,4,4};
 return {};
}
bool SkyArtCatalog::load(std::istream& in,uint32_t protocol){
 char h[12];if(protocol!=779||!in.read(h,12)||std::memcmp(h,"VSK1",4)||uint8_t(h[4])!=11||uint8_t(h[5])!=3||h[6]||h[7]||uint8_t(h[8])!=sky_art_tile_count||h[9]||uint8_t(h[10])!=0||uint8_t(h[11])!=1)return false;
 std::vector<ModTexturePixels> next(sky_art_tile_count);std::vector<uint8_t> clouds(sky_cloud_bytes);
 for(auto& tile:next)if(!in.read(reinterpret_cast<char*>(tile.data()),tile.size()))return false;
 if(!in.read(reinterpret_cast<char*>(clouds.data()),clouds.size())||in.peek()!=EOF||in.bad())return false;
 tiles_.swap(next);clouds_.swap(clouds);return true;
}
bool SkyArtCatalog::cloud(int64_t x,int64_t z,std::array<uint8_t,4>& rgba)const noexcept{
 if(clouds_.size()!=sky_cloud_bytes)return false;
 const auto at=((uint64_t(z)&255)*sky_cloud_side+(uint64_t(x)&255))*4;std::memcpy(rgba.data(),clouds_.data()+at,4);return true;
}
}
