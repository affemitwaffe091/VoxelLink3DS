#pragma once
#include <atomic>
#include "native_item_projection.hpp"
#include "native_actor_projection.hpp"
#include "native_font_projection.hpp"
#include "native_gui_projection.hpp"
#include "native_armor_trim_projection.hpp"
#include "native_world_actor_art.hpp"
#include "native_particle_projection.hpp"
#include "native_map_projection.hpp"
#include "native_item_style_projection.hpp"
#include "native_sky_art_projection.hpp"
namespace mc {
struct NativeVersionReport {
    NativeIconProjectionReport icons;
    NativeMaterialProjectionReport materials;
    NativeActorProjectionReport actors;
    NativeFontReport font;
    NativeGuiReport gui;
    NativeArmorTrimReport trims;
    NativeWorldActorArtReport art;
    NativeParticleReport particles;
    NativeMapReport maps;
    NativeItemStyleReport item_styles;
    NativeSkyArtReport sky;
    uint32_t fact_tables=0,generation=0;
    uint64_t bytes=0;
    std::string asset_root,vft_sha256;
    std::vector<std::string> quarantined;
};
// Installer-generated resources reside under this fresh version subdirectory.
// Existing legacy owner bundle is never modified. Receipt validates local
// integrity only, NOT authorization or exact completeness of game features.
std::string native_version_asset_root(const std::string& version_root,uint32_t protocol);
// Runtime compatibility never marks a prior generation as a completed current install.
bool validate_native_runtime_version(const std::string& version_root,uint32_t protocol,NativeVersionReport&,std::array<uint8_t,32>& icon_digest,bool& latest);
// Optional cooperative cancellation; no report/digest/latest changes on failure.
bool validate_native_runtime_version(const std::string& version_root,uint32_t protocol,NativeVersionReport&,std::array<uint8_t,32>& icon_digest,bool& latest,const std::atomic<bool>* cancel);
bool validate_native_version(const std::string& version_root,uint32_t protocol,NativeVersionReport&);
bool validate_native_version(const std::string& version_root,uint32_t protocol,NativeVersionReport&,const std::atomic<bool>* cancel);
// Exact requested historical root, read-only; never relabels as current.
bool validate_native_version_generation(const std::string& version_root,uint32_t protocol,unsigned generation,NativeVersionReport&,std::array<uint8_t,32>& icon_digest);
bool validate_native_version_generation(const std::string& version_root,uint32_t protocol,unsigned generation,NativeVersionReport&,std::array<uint8_t,32>& icon_digest,const std::atomic<bool>* cancel);
bool generate_native_version(const std::string& jar,uint32_t protocol,ResourceProgress&,const std::string& version_root,NativeVersionReport&,bool repair=false);
}
