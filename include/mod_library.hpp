#pragma once
#include <string>
#include <cstdint>
#include <vector>
#include "resource_pack_format.hpp"
namespace mc {
enum class PackageKind {fabric,quilt,forge,neoforge,modrinth,curseforge,resource,unknown};
struct LocalPackage {
    std::string filename,name,game,loader,version;
    PackageKind kind=PackageKind::unknown;
    unsigned files=0;
    bool valid=false;
    // Library enablement, not Java execution. Native resource packs still
    // require explicit projection/activation and may be unsupported.
    bool enabled=true;
    std::string store_project,store_version;
    bool store_receipt_present=false,store_identity_verified=false;
    ResourcePackFormatReport resource_format;
};
constexpr unsigned local_package_cap=64;
std::string instance_package_path(unsigned instance);
inline const char* package_kind_name(PackageKind k){
    switch(k){case PackageKind::fabric:return "Fabric Java mod";case PackageKind::quilt:return "Quilt Java mod";
    case PackageKind::forge:return "Forge Java mod";case PackageKind::neoforge:return "NeoForge Java mod";
    case PackageKind::modrinth:return "Modrinth modpack";case PackageKind::curseforge:return "CurseForge modpack";
    case PackageKind::resource:return "Resource pack";default:return "Unknown package";}
}
// Read metadata only; never extract or run code. A mod archive can be valid
// metadata but is NOT supported by the native runtime just because it is listed.
LocalPackage inspect_package(const std::string& path,const std::string& filename);
// verify_store_receipts is intended for worker scans, not per-frame UI.
bool scan_packages(const std::string& root,std::vector<LocalPackage>& out,bool create_root,bool verify_store_receipts=false);
bool set_package_enabled(const std::string& root,const std::string& filename,bool enabled);
bool local_package_enabled(const std::string& root,const std::string& filename,bool& enabled);
// UI must confirm retirement. Only the exact archive is moved; downloaded
// dependency data stays intact. A retired archive can be restored.
struct LocalRetiredPackage {
    std::string retired_name,original_name;
    uint64_t bytes=0;
    bool original_known=false;
};
bool list_retired_packages(const std::string& root,std::vector<LocalRetiredPackage>&);
bool retire_package(const std::string& root,const std::string& filename,std::string& retired_name);
bool restore_retired_package(const std::string& root,const std::string& retired_name,const std::string& filename);
// Explicit permanent archive removal only after a separate user confirmation.
bool purge_retired_package(const std::string& root,const std::string& retired_name);
bool read_modrinth_index(const std::string& archive,std::string& out);
}
