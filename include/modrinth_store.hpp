#pragma once
#include "resource_download.hpp"
#include "native_mod_resource_archive.hpp"
#include <string>
#include <vector>
namespace mc {
enum class StoreKind:unsigned { modpack, resourcepack, mod };
constexpr unsigned store_kind_count=3;
inline const char* store_kind_name(StoreKind k){
    switch(k){case StoreKind::modpack:return "Modpacks";case StoreKind::resourcepack:return "Resource packs";case StoreKind::mod:return "Java mods";}return "";
}
struct StoreProject {std::string id,title,description,author,slug;};
enum class StoreDependencyKind { required, optional, incompatible, embedded };
struct StoreDependency {
    std::string project,version,file;
    StoreDependencyKind kind=StoreDependencyKind::required;
};
struct StoreFilter {std::string game="26.4.1",loader;};
bool valid_store_filter(const StoreFilter&);
struct StoreFile {
    std::string project,version,title,filename,url,sha1,sha512;
    uint32_t size=0;
    std::vector<StoreDependency> dependencies;
    std::string game,loader; // selected dependency context, not native execution
    std::vector<std::string> loaders; // actual compatible Java loaders from version metadata
};
// Resolver returns an exact pinned version or a compatible version for a project.
// No installation or network occurs in the planner. Optional dependencies are
// listed but not fetched without explicit opt-in. Java jars remain non-executable.
using StoreDependencyLookup=bool(*)(void*,const StoreDependency&,const StoreFilter&,StoreFile&);
enum class StorePlanError {none,invalid,unresolved,conflict,cycle,budget};
struct StoreInstallPlan {
    std::vector<StoreFile> required;
    std::vector<StoreDependency> optional,embedded,incompatible;
    uint64_t bytes=0;
};
StorePlanError plan_store_dependencies(const StoreFile&,const StoreFilter&,StoreDependencyLookup,void*,StoreInstallPlan&);
struct StoreInstalledIdentity {std::string project,version;bool enabled=true;};
struct StoreInstalledManifest {StoreInstalledIdentity identity;std::vector<StoreDependency> dependencies;bool metadata_known=false;};
// Evaluates the post-activation active set. Missing exact reverse metadata
// blocks a replacement of an existing active version, but not unrelated
// downloaded-only archives/disabled packages. No network occurs here.
StorePlanError validate_store_reverse_dependencies(const StoreInstallPlan&,const std::vector<StoreInstalledManifest>&,bool allow_update);
enum class StoreUpdateStatus {invalid,current,available};
StoreUpdateStatus store_update_status(const StoreInstalledIdentity&,const StoreFile&);
// Disabled archives remain installed but do not participate in the active set.
// allow_update assumes the caller actually disables superseded active versions
// after verified download, rather than silently leaving two active versions.
bool validate_store_plan(const StoreInstallPlan&,const std::vector<StoreInstalledIdentity>& existing={},bool allow_update=false);
std::string store_destination_name(const StoreFile&,StoreKind);
constexpr uint32_t store_file_cap=64u*1024u*1024u;
constexpr uint32_t store_archive_cap(StoreKind kind){return kind==StoreKind::mod?native_mod_archive_cap:store_file_cap;}
bool parse_store_projects(const std::string&,StoreKind,std::vector<StoreProject>&);
bool parse_store_file(const std::string&,const StoreProject&,StoreKind,StoreFile&,const StoreFilter& filter={});
bool valid_store_file(const StoreFile&,StoreKind);
#if defined(__3DS__) || defined(VOXELLINK_RESOURCE_CURL)
bool browse_store(StoreKind,const char* ca,ResourceProgress&,std::vector<StoreProject>&,const std::string& query={},unsigned offset=0,const StoreFilter& filter={});
bool resolve_store_file(const StoreProject&,StoreKind,const char* ca,ResourceProgress&,StoreFile&,const StoreFilter& filter={});
bool lookup_store_dependency(void* context,const StoreDependency&,const StoreFilter&,StoreFile&);
struct StoreLookupContext {const char* ca;ResourceProgress* progress;};
void download_store_plan(const StoreInstallPlan&,const char* ca,const char* root,ResourceProgress&);
void download_store_file(const StoreFile&,StoreKind,const char* ca,const char* root,ResourceProgress&);
#endif
}
