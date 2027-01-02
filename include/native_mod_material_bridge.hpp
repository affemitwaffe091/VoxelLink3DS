#pragma once
#include "native_gameplay_facts.hpp"
#include "native_mod_resource_archive.hpp"
#include "full_vanilla_materials.hpp"
#include "item_icons.hpp"
namespace mc {
struct NativeModTerrainRequest {std::string mod_id;std::vector<std::string> block_namespaces,item_namespaces;};
struct NativeModTerrainReport {unsigned blocks=0,expected=0,bound=0,tiles=0,items_expected=0,items_bound=0;size_t retained_bytes_estimate=0;std::string refusal;};
// CPU worker-only before any native world/GPU binding. All requested exact
// NFG/owner-verified artifact states and items must bind. A failed operation
// leaves these CPU visual catalogs unchanged; the caller discards the entire
// prepared join plan if any required installed module fails.
bool bind_verified_native_mod_visuals(FullVanillaMaterials&,ItemIconOverlay&,const NativeGameplayFacts&,const NativeCompatibilityIdentity&,std::string_view source_sha256,const NativeModResourceArchive&,const NativeModTerrainRequest&,ResourceProgress&,NativeModTerrainReport&);
}
