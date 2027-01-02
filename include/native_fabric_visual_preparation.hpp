#pragma once
#include "native_fabric_preparation.hpp"
#include "native_mod_material_bridge.hpp"
#include "prepared_visual_materials.hpp"
namespace mc {
// Combined CPU-only pre-world candidate. The existing verified base visual
// catalog is consumed, augmented only with exact compiled-module requests,
// and discarded wholesale on any mismatch. No GPU/world/session/provider.
struct NativeFabricVisualPreparation {
    NativeFabricPreparationJob facts_job;
    std::vector<NativeModTerrainRequest> requests;
    std::unique_ptr<PreparedVisualMaterials> visual;
    ItemIconOverlay mod_icons;
    std::vector<NativeModTerrainReport> reports;
    std::vector<std::string> completed;
    bool valid=false;
    void discard(){valid=false;mod_icons.clear();reports.clear();completed.clear();}
    bool ready()const{return valid&&visual&&facts_job.prepared.ready()&&completed.size()==requests.size();}
    bool run(std::unique_ptr<PreparedVisualMaterials> base);
    void cancel(){facts_job.progress.cancel=true;}
};
}
