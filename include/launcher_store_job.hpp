#pragma once
#include "modrinth_store.hpp"
#include "modpack_plan.hpp"
#include "mod_library.hpp"
#include <atomic>
namespace mc {
// Return all active exact-verified archive identities; deliberately keep
// multiple versions of the same project to detect conflicts. Filename-only
// advisory identities are never accepted as installed dependencies.
std::vector<StoreInstalledIdentity> active_store_identities(const std::vector<LocalPackage>&);
// Re-scan current profile and hash only enabled archives relevant to the
// selected dependency closure. An advisory overlapping identity without a
// valid receipt blocks acquisition until the user disables/reacquires it.
bool verify_relevant_active_store_identities(const std::string& root,const StoreInstallPlan&,std::vector<StoreInstalledIdentity>&,std::string& why);
// Failed/partial acquisitions retain downloaded bytes but must not silently
// activate newly introduced archives. Existing filenames are never changed.
bool disable_uncommitted_store_archives(const std::string& root,const std::vector<LocalPackage>& before,const std::vector<std::string>& planned_names);
struct LauncherStoreJob {
    enum Operation {none=0,browse=1,resolve=2,download=3,download_pack=4,check_update=5};
    ResourceProgress progress;
    StoreKind kind=StoreKind::modpack;
    int operation=none;
    StoreProject project;std::string query;unsigned offset=0,instance=0;
    StoreFile file;
    PackPlan pack_plan;
    StoreFilter filter;
    StoreInstallPlan install_plan;
    std::vector<StoreInstalledIdentity> installed;
    std::vector<LocalPackage> packages_before,packages_after;
    StoreInstalledIdentity update_identity;std::string update_filename;
    bool dependency_checked=false,update_current=false,update_mode=false,pinned_fabric_api=false;
    std::string dependency_note;
    std::vector<StoreProject> projects;
    std::string root;
    std::atomic<bool> done{false};
    void run();
};
}
