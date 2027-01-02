#include "mod_library.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(int argc,char** argv){
    assert(argc==2);std::vector<LocalPackage> p;
    assert(scan_packages(argv[1],p,false)&&p.size()==7);
    auto find=[&](const char* n)->const LocalPackage&{for(auto& x:p)if(x.filename==n)return x;assert(false);return p[0];};
    auto& fab=find("fabric.jar");assert(fab.valid&&fab.kind==PackageKind::fabric&&fab.name=="Example Fabric"&&fab.game==">=26.4");
    auto& neo=find("neo.jar");assert(neo.valid&&neo.kind==PackageKind::neoforge);
    auto& mr=find("pack.mrpack");assert(mr.valid&&mr.kind==PackageKind::modrinth&&mr.game=="26.4.1"&&mr.files==2);
    auto& cf=find("curse.zip");assert(cf.valid&&cf.kind==PackageKind::curseforge&&cf.files==1);
    auto& res=find("resource.zip");assert(res.valid&&res.kind==PackageKind::resource&&res.resource_format.status==ResourcePackFormatStatus::compatible&&res.resource_format.minimum.major==104&&res.resource_format.maximum.minor==1);
    assert(!find("bad.jar").valid&&!find("deep.mrpack").valid);
    assert(instance_package_path(0)!=instance_package_path(1)&&instance_package_path(4).empty());
    assert(set_package_enabled(argv[1],"resource.zip",false));
    assert(scan_packages(argv[1],p,false)&&!find("resource.zip").enabled);
    assert(!set_package_enabled(argv[1],"../resource.zip",true));
    std::string retired;assert(retire_package(argv[1],"resource.zip",retired));
    assert(scan_packages(argv[1],p,false)&&p.size()==6);
    std::vector<LocalRetiredPackage> removed;
    assert(list_retired_packages(argv[1],removed)&&removed.size()==1&&removed[0].original_known&&removed[0].original_name=="resource.zip"&&removed[0].bytes>0);
    assert(!restore_retired_package(argv[1],retired,"other.zip"));
    assert(restore_retired_package(argv[1],retired,"resource.zip"));
    assert(list_retired_packages(argv[1],removed)&&removed.empty());
    assert(scan_packages(argv[1],p,false)&&p.size()==7&&!find("resource.zip").enabled);
    assert(set_package_enabled(argv[1],"resource.zip",true)&&scan_packages(argv[1],p,false)&&find("resource.zip").enabled);
    assert(retire_package(argv[1],"bad.jar",retired)&&purge_retired_package(argv[1],retired));
    assert(!restore_retired_package(argv[1],retired,"bad.jar"));
    puts("Fabric, NeoForge, Modrinth, CurseForge, resource ZIP discovery and malformed/deep metadata rejection PASS");
}
