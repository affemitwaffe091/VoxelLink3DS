#pragma once
#include "instance_registry.hpp"
#include "obsolete_native_catalogs.hpp"
#include "launcher_updates.hpp"
#include <atomic>
namespace mc {
enum class MaintenanceOperation {duplicate,retired_cleanup,export_instance,import_instance,list_exports,clear_source_cache,repair_certificates,obsolete_cleanup,update_history};
struct LauncherMaintenanceJob {
    InstanceRegistry* registry=nullptr;
    MaintenanceOperation operation=MaintenanceOperation::duplicate;
    unsigned source=0,dest=0;
    std::string name,key;
    std::vector<InstanceRegistry::ExportInfo> exports;
    std::vector<AppUpdateHistory> updates;
    ObsoleteNativeCatalogs removed;
    bool ok=false;
    std::atomic<bool> done{true};
    void run();
    const char* success_text()const;
    const char* failure_text()const;
};
}
