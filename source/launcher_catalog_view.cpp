#include "launcher_catalog_view.hpp"
#include "launcher.hpp"
#include "launcher_install.hpp"
#include "launcher_storage.hpp"
namespace mc {
void sync_launcher_instances(Launcher& launcher,const InstanceRegistry* registry,unsigned active,const InstanceNames& legacy){
    if(active>=instance_count)return;
    launcher.active_instance=active;
    if(!registry||!registry->ready()){launcher.instance_names=legacy;return;}
    for(unsigned i=0;i<instance_count;++i){
        const auto& entry=registry->entries()[i];
        launcher.instance_names[i]=entry.name;launcher.instance_versions[i]=entry.version;
        launcher.instance_present[i]=entry.present;launcher.instance_bytes[i]=registry->storage_bytes(i);
    }
    launcher.version_name=registry->entries()[active].version;
    const auto retired=registry->retired_storage();launcher.retired_count=retired.count;launcher.retired_bytes=retired.bytes;
}
void sync_launcher_storage(Launcher& launcher,const std::string& path){
    const auto free=launcher_storage(path);launcher.storage_available_known=free.known;launcher.storage_available_bytes=free.bytes;
}
void sync_launcher_runtime_view(Launcher& launcher,const RuntimeAssetSelection& assets){
    launcher.catalog_present=!assets.root.empty();
    const bool verified=launcher.catalog_present&&assets.managed;
    launcher.resource_bound=verified?assets.bound_states:0;launcher.resource_unknown=verified?assets.unknown_states:0;
    launcher.resource_icons=verified?assets.icon_count:0;
}
void refresh_launcher_installed_versions(Launcher& launcher,const std::string& parent){
    launcher.installed_versions.clear();if(!launcher.catalog_present||parent.empty())return;
    for(const auto& version:launcher.versions){
        if(!version.playable()||!valid_version_id(version.id))continue;
        VersionInstallation receipt;
        if(load_version_installation(parent+"/"+version.id,version,receipt))launcher.installed_versions.insert(version.id);
    }
}
}
