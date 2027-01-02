#pragma once
#include "native_mod_assets.hpp"
#include "item_icons.hpp"
namespace mc {
struct NativeModStateVisualRequest {uint32_t local_state;std::string block,canonical_properties;};
struct NativeModItemVisualRequest {uint32_t local_item;std::string item;};
struct NativeModVisualReport {NativeModAssetReport archive{};unsigned state_models=0,item_icons=0,flat_icons=0,model_icons=0,tiles=0,geometry_elements=0;size_t retained_bytes_estimate=0;};
constexpr size_t native_mod_visual_retained_cap=8u*1024u*1024u;
struct NativeModVisuals {ModMaterialAtlas terrain;ItemIconOverlay icons;NativeModVisualReport report;};
// CPU worker-only candidate, all required explicit stable ids must bind. No
// claim of runtime dynamic/weighted models, mod execution or admission.
// Request IDs come from separately receipt-validated native facts; archive
// identity must be the exact audited artifact, not just a filename.
bool prepare_native_mod_visuals(const NativeModResourceArchive&,const NativeModArchiveIdentity& expected,
    const std::vector<NativeModStateVisualRequest>&,const std::vector<NativeModItemVisualRequest>&,
    ResourceProgress&,NativeModVisuals&);
}
