#pragma once
#include "launcher_versions.hpp"
#include "native_fabric_catalog.hpp"
#include "native_fabric_audit.hpp"
#include "launcher_updates.hpp"
#include "launcher_server_status.hpp"
#include "sound_effect_catalog.hpp"
#include "client_session.hpp"
#include <atomic>
namespace mc {
// Independent launcher tasks own immutable request inputs and their results.
// Main owns lifecycle (creation, cancellation, join), rendering and UI state.
// No task operates on the authenticated gameplay connection or UI object.
struct LauncherVersionJob {
    ResourceProgress progress;
    std::vector<CatalogVersion> versions;
    std::string fabric_game; // empty selects ordinary Vanilla catalog
    std::vector<FabricLoaderVersion> fabric_loaders;
    std::vector<FabricApiVersion> fabric_apis;
    bool fabric_api_catalog=false;
    bool used_cache=false;
    unsigned instance=0;uint64_t generation=0;
    std::atomic<bool> done{true};
    void run();
};
struct LauncherFabricAuditJob {
    ResourceProgress progress;
    std::string packages;NativeFabricProfile profile;
    uint32_t protocol=0;unsigned instance=0;uint64_t generation=0;
    NativeFabricAudit report;
    void run();
};
struct LauncherUpdateJob {
    ResourceProgress progress;
    AppUpdateRelease release;
    AppUpdateCheck result=AppUpdateCheck::failed;
    std::string staged;
    bool staging=false;
    void run();
};
struct LauncherSoundLibraryJob {
    ResourceProgress progress;
    EffectCatalogReport report;
    bool full=false;
    std::atomic<bool> done{true};
    void run();
};
struct LauncherBrowserProbeJob {
    ClientSession connection;
    Endpoint endpoint{};
    std::string id;
    unsigned instance=0;
    LauncherServerCheck result{};
    std::atomic<bool> cancel{false},done{false};
    void run();
};
}
