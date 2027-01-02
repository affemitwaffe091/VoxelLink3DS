#pragma once
#include "native_version_assets.hpp"
namespace mc {
struct NativeLayeredReport {
    uint32_t kept_states=0,new_states=0,lost_states=0,kept_icons=0,new_icons=0,lost_icons=0;
    uint32_t candidate_models=0,candidate_blockstates=0,candidate_items=0,candidate_textures=0;
    uint32_t nonvisual_entries=0,unknown_entries=0;
    NativeMaterialProjectionReport materials;
    NativeIconProjectionReport icons;
    NativeFontReport font;
    NativeGuiReport gui;
    NativeArmorTrimReport trims;
    NativeWorldActorArtReport art;
    NativeParticleReport particles;
    NativeMapReport maps;
    NativeItemStyleReport item_styles;
    NativeSkyArtReport sky;
};
struct NativeLayeredAssets {
    std::vector<uint8_t> vft,vii,actors,signs,banner_patterns,banner_dyes,icon_coverage,dynamic_item_icons,bitmap_font,gui_sprites,armor_trims,world_actor_art,particle_sprites,map_art,item_styles,sky_art;
    std::vector<NativeIconBinding> icon_bindings;
    NativeMaterialExtras extras;
    std::array<uint8_t,32> item_digest{};
};
// Explicit local/consented immutable layers, lowest to highest priority.
// Intended off-main-thread with no resident gameplay world. Never emits a
// server pack acknowledgement or mutates a live GPU/catalog. On failure
// output is unchanged; report includes lost-state/icon diagnostics when known.
// Version root must contain the matching validated native vanilla catalog.
bool project_native_layered_assets(const std::string& jar,const std::string& version_root,uint32_t protocol,const std::vector<const LocalResourcePack*>& layers,ResourceProgress&,NativeLayeredAssets&,NativeLayeredReport&,bool finalize=true);
bool project_native_layered_assets(const std::string& jar,const std::string& version_root,uint32_t protocol,const std::vector<const LocalResourcePack*>& layers,ResourceProgress&,NativeLayeredAssets&,NativeLayeredReport&,bool finalize,NativeLayerReadAudit*);struct NativeLayeredInstall {
    NativeLayeredReport report;
    std::string visual_root,stack_digest,base_receipt_sha256,base_asset_root,vft_sha256;
    unsigned generation=0;
    bool latest=false,matches_selected_base=false;
    std::array<uint8_t,32> item_digest{};
    uint64_t bytes=0;
    std::vector<std::string> quarantined;
};
// Version-scoped derived graphics only, reusable from an instance's selected
// resource pack configuration. Base factual tables remain in the base root.
bool native_layer_stack_id(uint32_t protocol,const std::vector<const LocalResourcePack*>&,std::string&);
// Read-only activation against the exact runtime-selected verified base and
// actual ordered local archive SHA256s. Earlier SHA256 receipt layouts may
// remain playable after app upgrade; V12+ exact same world/icon payload may
// preserve prior verified pack visuals while newer optional art awaits refresh.
// Never label these prior visuals as current install or bypass corrupt current roots.
bool validate_native_layered_runtime_pack(const std::string& version_root,const std::string& projection_parent,uint32_t protocol,const std::vector<const LocalResourcePack*>&,NativeLayeredInstall&);
bool validate_native_layered_runtime_pack(const std::string& version_root,const std::string& projection_parent,uint32_t protocol,const std::vector<const LocalResourcePack*>&,NativeLayeredInstall&,const std::atomic<bool>* cancel);
bool validate_native_layered_pack(const std::string& version_root,const std::string& projection_parent,uint32_t protocol,const std::string& stack_digest,NativeLayeredInstall&);
bool validate_native_layered_pack(const std::string& version_root,const std::string& projection_parent,uint32_t protocol,const std::string& stack_digest,NativeLayeredInstall&,const std::atomic<bool>* cancel);
bool generate_native_layered_pack(const std::string& jar,const std::string& version_root,const std::string& projection_parent,uint32_t protocol,const std::vector<const LocalResourcePack*>& layers,ResourceProgress&,NativeLayeredInstall&,bool repair=false);
// When requested, audit successful layer reads even for a validated cache;
// the audited output must byte-match the existing generated assets.
bool generate_native_layered_pack(const std::string& jar,const std::string& version_root,const std::string& projection_parent,uint32_t protocol,const std::vector<const LocalResourcePack*>& layers,ResourceProgress&,NativeLayeredInstall&,bool repair,NativeLayerReadAudit*);
}
