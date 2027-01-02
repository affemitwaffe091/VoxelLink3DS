#pragma once
#include "mod_library.hpp"
#include "modrinth_store.hpp"
namespace mc {
// The worker supplies exact receipt-backed pre/post snapshots. No hashes or
// network requests run in this planner; all paths are the exact catalog names.
struct StoreMarkerChange {
    std::string filename;
    bool current_enabled=false,target_enabled=false,rollback_enabled=false;
};
enum class StoreActivationError { none, missing_receipt, conflict, invalid };
struct StoreActivationPlan {
    std::vector<StoreMarkerChange> changes;
    std::vector<std::string> superseded,selected;
    StoreActivationError error=StoreActivationError::invalid;
};
StoreActivationPlan plan_store_activation(const StoreFile& root,StoreKind,
    const StoreInstallPlan&,const std::vector<LocalPackage>& before,const std::vector<LocalPackage>& after,bool allow_update,bool activate=true);
using StoreMarkerWrite=bool(*)(void*,const std::string&,bool);
struct StoreActivationResult {bool applied=false,rollback_ok=false;};
bool rollback_store_activation(const StoreActivationPlan&,StoreMarkerWrite,void*);
StoreActivationResult apply_store_activation(const StoreActivationPlan&,StoreMarkerWrite,void*);
}
