#pragma once
#include "resource_download.hpp"
#include "mc_versions.hpp"
#include <string>
#include <string_view>
#include <vector>
namespace mc {
enum class VersionKind { release,snapshot,legacy };
struct CatalogVersion {
    std::string id,url,sha1,release_time;
    VersionKind kind=VersionKind::legacy;
    uint32_t protocol=0;
    bool playable()const{return protocol&&version_capability(protocol).playable()&&id==version_capability(protocol).display_name;}
};
struct VersionFiles {
    std::string id,metadata_sha1,client_url,client_sha1,index_url,index_sha1,index_id;
    uint32_t client_size=0,index_size=0;
};
constexpr size_t version_manifest_limit=2*1024*1024;
bool valid_version_id(std::string_view);
bool parse_version_manifest(std::string_view,std::vector<CatalogVersion>&);
bool load_version_catalog(const std::string& path,std::vector<CatalogVersion>&);
bool parse_version_metadata(std::string_view,const CatalogVersion&,VersionFiles&);
std::string version_install_path(std::string_view id);
struct VersionInstallation {
    std::string id,source_version,metadata_sha1;
    uint32_t protocol=0,wire_abi=0;
};
bool load_version_installation(const std::string& root,const CatalogVersion&,VersionInstallation&);
bool install_cached_version_metadata(const std::string& source,const std::string& version_root,const CatalogVersion&,std::string_view source_version,VersionInstallation&);
// Removes only the independently verified version metadata receipt and JSON.
// Shared native game data and raw source cache are never deleted here. Caller
// must ensure no current instance requires this version and confirm removal.
bool remove_version_installation(const std::string& root,const CatalogVersion&,bool confirmed);

const CatalogVersion* find_catalog_version(const std::vector<CatalogVersion>&,std::string_view);
#if defined(__3DS__) || defined(VOXELLINK_RESOURCE_CURL)
// Requires verified public TLS trust and a directory owned by the launcher.
void refresh_version_catalog(ResourceProgress&,const char* ca,const std::string& path,std::vector<CatalogVersion>&);
void acquire_version_metadata(ResourceProgress&,const char* ca,const std::string& root,const CatalogVersion&,std::string_view source_version,VersionInstallation&);
#endif
}
