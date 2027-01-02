#include "launcher_catalog_view.hpp"
#include "launcher.hpp"
#include "launcher_install.hpp"
#include <cassert>
#include <filesystem>
#include <iostream>
using namespace mc;
int main(int argc,char** argv){
    assert(argc==2||argc==3);const std::string root=argv[1];Launcher l;
    auto legacy=default_instance_names();legacy[0]="Legacy";
    sync_launcher_instances(l,nullptr,0,legacy);assert(l.instance_names[0]=="Legacy");
    InstanceRegistry registry(root+"/instances");assert(registry.load(default_instance_names(),0));assert(registry.create(1,"Profile"));assert(registry.select(1));
    sync_launcher_instances(l,&registry,1,legacy);assert(l.active_instance==1&&l.instance_names[1]=="Profile"&&l.instance_present[1]&&!l.instance_present[3]);
    sync_launcher_storage(l,root);assert(l.storage_available_known);sync_launcher_storage(l,root+"/missing");assert(!l.storage_available_known&&!l.storage_available_bytes);
    const CatalogVersion known{"26.4.1","https://piston-meta.mojang.com/v1/packages/9e644161ef390571bf01f72f722d6a428aedbbfd/26.4.1.json","9e644161ef390571bf01f72f722d6a428aedbbfd","",VersionKind::release,779};
    l.versions={known,{"1.21.11","","","",VersionKind::release,774}};
    sync_launcher_runtime_view(l,{});l.installed_versions.insert("old");refresh_launcher_installed_versions(l,root);assert(l.installed_versions.empty()&&!l.catalog_present);
    RuntimeAssetSelection assets;assets.root=root+"/native";assets.managed=true;assets.bound_states=37825;assets.unknown_states=12;assets.icon_count=1685;
    sync_launcher_runtime_view(l,assets);assert(l.catalog_present&&l.resource_bound==37825&&l.resource_unknown==12&&l.resource_icons==1685);
    refresh_launcher_installed_versions(l,root);assert(l.installed_versions.empty());
    auto legacy_candidate=assets;legacy_candidate.managed=false;sync_launcher_runtime_view(l,legacy_candidate);
    assert(l.catalog_present&&!l.resource_bound&&!l.resource_unknown&&!l.resource_icons);sync_launcher_runtime_view(l,assets);
    if(argc==3){
        std::filesystem::create_directories(root+"/26.4.1");VersionInstallation receipt;
        assert(install_cached_version_metadata(argv[2],root+"/26.4.1",known,"26.4.1",receipt));
        refresh_launcher_installed_versions(l,root);assert(l.installed_versions==std::set<std::string>{"26.4.1"});
        sync_launcher_runtime_view(l,{});refresh_launcher_installed_versions(l,root);assert(l.installed_versions.empty());
    }
    std::cout<<"launcher owner view: exact instance, storage, asset and version receipt gates passed\n";
}
