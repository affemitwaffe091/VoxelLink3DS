#pragma once
#include "world_atmosphere.hpp"
#include "sky_art_catalog.hpp"
#include "atlas.hpp"
#include "textured_mesh.hpp"
namespace mc {
// Separate camera-local background from depth-tested weather. Actual
// owner textures are optional; geometry and atmospheric transitions are
// deliberately inexpensive approximations for the native handheld.
// Additive celestial RGB reference for host oracle; source alpha fades brightness.
constexpr uint8_t celestial_additive_channel(uint8_t destination,uint8_t source,uint8_t alpha) noexcept{unsigned v=unsigned(destination)+(unsigned(source)*alpha+127)/255;return uint8_t(v>255?255:v);}
TexturedMesh build_sky_art(const AtmosphereFrame&,std::string_view dimension,const TextureAtlas&,size_t limit=2400);
std::vector<MeshVertex> build_cloud_mask(const AtmosphereFrame&,const SkyArtCatalog&,Vec3 eye,uint64_t now,size_t limit=1500);
TexturedMesh build_weather_art(const AtmosphereFrame&,std::vector<PrecipitationSample>,const TextureAtlas&,uint64_t now,size_t limit=486);
}
