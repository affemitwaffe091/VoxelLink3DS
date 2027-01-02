#pragma once
#include "native_mod_assets.hpp"
#include <atomic>
namespace mc {
// Explicit, local, read-only data inspection. No code execution, installation,
// network, registry ID fabrication, or retained catalog allocation.
struct LauncherModInspectionJob {
    ResourceProgress progress;
    std::string root,filename;
    unsigned instance=0;
    NativeModAssetReport report{};
    std::atomic<bool> done{true};
    void run();
};
}
