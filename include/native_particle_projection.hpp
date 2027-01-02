#pragma once
#include "native_item_projection.hpp"
namespace mc {
struct NativeParticleReport {unsigned represented=0,unsupported=0,tiles=0,resampled=0;uint64_t bytes=0;};
bool project_native_particle_sprites(NativeAssetArchive&,uint32_t protocol,ResourceProgress&,std::vector<uint8_t>&,NativeParticleReport&);
}
