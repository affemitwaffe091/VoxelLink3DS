#pragma once
#include "resource_download.hpp"
#include "mod_texture.hpp"
#include "atlas_geometry.hpp"
#include <array>
#include <set>
#include <memory>
#include <vector>
namespace mc {
class TextureAtlas;
// Same integer isometric raster used by native vanilla item projection.
// Local model geometry and caller-owned verified atlas only.
bool raster_native_atlas_icon(const TextureAtlas&,const std::vector<AtlasGeometryElement>&,ModTexturePixels&);
void composite_native_icon_layer(ModTexturePixels&,const ModTexturePixels&);
struct NativeIconProjectionReport;
struct NativeIconBinding;
struct NativeMaterialProjectionReport;
struct NativeMaterialExtras;
// Successful immutable selected-layer reads, not a claim all semantics applied.
struct NativeLayerReadAudit {std::set<std::string> paths;};
// Shared bounded read-only archive access for device-side resource projectors.
// Opening verifies the exact authorized client artifact. No extraction.
class NativeAssetArchive {
public:
    NativeAssetArchive();
    ~NativeAssetArchive();
    NativeAssetArchive(const NativeAssetArchive&)=delete;
    NativeAssetArchive& operator=(const NativeAssetArchive&)=delete;
    bool open_verified(const std::string& jar,uint32_t protocol,ResourceProgress&);
    bool ready(uint32_t protocol)const;
    // Explicit, already authorized immutable local resource packs sorted
    // low-to-high priority. Worker owns pack lifetime until all reads finish.
    bool set_resource_layers(const std::vector<const LocalResourcePack*>&);
    void set_read_audit(NativeLayerReadAudit*);
    bool item_source_digest(uint32_t protocol,std::array<uint8_t,32>&)const;
    bool contains(const std::string& asset_path)const;
    bool read(const std::string& asset_path,size_t limit,std::vector<uint8_t>& out);
    // Ordered highest-to-lowest definitions, original owner file last. Used
    // by resource types which merge providers rather than replace a single file.
    bool read_sources(const std::string& asset_path,size_t limit,std::vector<std::vector<uint8_t>>& out);
private:
    friend bool project_native_item_icons(NativeAssetArchive&,uint32_t,ResourceProgress&,std::vector<uint8_t>&,NativeIconProjectionReport&,bool,std::vector<NativeIconBinding>*,std::vector<uint8_t>*,std::vector<uint8_t>*);
    friend bool project_native_vanilla_materials(NativeAssetArchive&,uint32_t,ResourceProgress&,std::vector<uint8_t>&,NativeMaterialProjectionReport&,bool,NativeMaterialExtras*);
    struct Impl;std::unique_ptr<Impl> impl_;
};

struct NativeIconProjectionReport {
    uint32_t flat=0,swatch=0,unsupported=0,unique_images=0,composed=0,model_proxy=0,idle_variant=0,pack_mapped=0,dynamic_items=0;
};
// Independently-authored bounded local projector for explicitly authorized
// exact official client input. Only simple, static 16x16 icon/swatch models.
// No Java execution, asset downloads, proprietary assets in the binary,
// generated registry guesses, or active pack content. Off-main-thread use.
struct NativeTileBinding {uint32_t tile;std::string path;};
struct NativeIconBinding {uint32_t item;uint8_t kind;std::string path;};
struct NativeMaterialExtras {
    std::vector<uint8_t> fluid_animation,flow_sprites,biome_kinds,block_animations,weighted_variants,coverage;
    std::vector<NativeTileBinding> static_tiles;
};
struct NativeMaterialProjectionReport {
    uint32_t bound=0,air=0,unsupported=0,weighted_representative=0,weighted_runtime=0,multipart=0,material_count=0,tile_count=0,animated_first_frame_tiles=0,animated_runtime_tiles=0,sheet_resampled_states=0,dynamic_approximate_states=0,invisible_model_states=0;
};
bool project_native_vanilla_materials(const std::string& jar,uint32_t protocol,ResourceProgress& progress,std::vector<uint8_t>& out,NativeMaterialProjectionReport& report,bool finalize=true,NativeMaterialExtras* extras=nullptr);
bool project_native_vanilla_materials(NativeAssetArchive&,uint32_t protocol,ResourceProgress&,std::vector<uint8_t>&,NativeMaterialProjectionReport&,bool finalize=true,NativeMaterialExtras* extras=nullptr);
bool project_native_item_icons(NativeAssetArchive&,uint32_t protocol,ResourceProgress&,std::vector<uint8_t>&,NativeIconProjectionReport&,bool finalize=true,std::vector<NativeIconBinding>* bindings=nullptr,std::vector<uint8_t>* coverage=nullptr,std::vector<uint8_t>* dynamic_frames=nullptr);
bool native_item_source_digest(uint32_t,std::array<uint8_t,32>&);
bool native_layer_source_digest(uint32_t,const std::vector<const LocalResourcePack*>&,std::array<uint8_t,32>&);
bool native_layer_source_digest_for_base(const std::array<uint8_t,32>& base,const std::vector<const LocalResourcePack*>&,std::array<uint8_t,32>&);
bool project_native_item_icons(const std::string& jar,uint32_t protocol,ResourceProgress& progress,std::vector<uint8_t>& out,NativeIconProjectionReport& report,bool finalize=true,std::vector<NativeIconBinding>* bindings=nullptr,std::vector<uint8_t>* coverage=nullptr,std::vector<uint8_t>* dynamic_frames=nullptr);
}
