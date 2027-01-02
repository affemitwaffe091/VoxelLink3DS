#pragma once
#include "instance_slots.hpp"
#include <string>
namespace mc {
struct Launcher;struct RuntimeAssetSelection;class InstanceRegistry;
// Owner-thread view synchronization only. No account, downloader, renderer,
// socket or profile mutation. A missing catalog is not an installed receipt.
void sync_launcher_instances(Launcher&,const InstanceRegistry*,unsigned,const InstanceNames&);
void sync_launcher_storage(Launcher&,const std::string& path);
void sync_launcher_runtime_view(Launcher&,const RuntimeAssetSelection&);
void refresh_launcher_installed_versions(Launcher&,const std::string& version_parent="sdmc:/voxellink-versions");
}
