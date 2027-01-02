#pragma once
#include "biome_tints.hpp"
#include "gameplay.hpp"
#include "mc_protocol.hpp"
#include "mesh.hpp"
namespace mc {
enum class Precipitation:uint8_t {none,rain,snow,unknown};
struct AtmosphereFrame {
 uint32_t clear=0x8bc6edff;
 float rain=0,thunder=0,daylight=1,stars=0;
 double phase=0;
 bool overworld=false,clock_known=false,moon_phase_known=false;
 uint8_t moon_phase=0;
};
class AtmosphereClock {
 int64_t last_game_time=0,last_ticks=0;float last_partial=0,last_rate=0;
 uint64_t received_at=0;bool anchor=false;
public:
 void reset(){*this={};}
 AtmosphereFrame sample(const WorldMetadata779&,const ModRegistry&,std::string_view dimension,
                        const BiomeEnvironment&,uint64_t now);
};
struct DistanceFog {
 bool enabled=false;float start=0,end=1;uint32_t color=0;
};
DistanceFog world_distance_fog(const AtmosphereFrame&,const BiomeEnvironment&,std::string_view dimension,
                               float view_distance,FluidKind submerged);
// Native presentation approximations, never gameplay/time or lighting changes.
std::vector<MeshVertex> build_sky_visuals(const AtmosphereFrame&,Vec3 eye,uint64_t now,size_t limit=1800,bool textured_celestial=false,bool exact_cloud_mask=false);
Precipitation vanilla_precipitation(std::string_view biome);
struct PrecipitationSample {Vec3 center,right;Precipitation kind=Precipitation::unknown;uint32_t seed=0;};
std::vector<PrecipitationSample> sample_precipitation(const AtmosphereFrame&,const ModRegistry&,const WorldLighting&,const WorldQuery&,Vec3 eye,uint64_t now,size_t limit=81);
std::vector<MeshVertex> build_precipitation(const AtmosphereFrame&,const ModRegistry&,const WorldLighting&,
                                          const WorldQuery&,Vec3 eye,uint64_t now,size_t limit=600);
}
