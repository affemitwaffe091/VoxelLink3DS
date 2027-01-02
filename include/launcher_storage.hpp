#pragma once
#include <cstdint>
#include <limits>
#include <string>
#include <sys/statvfs.h>
namespace mc {
struct StorageAvailability {bool known=false;uint64_t bytes=0;};
inline StorageAvailability launcher_storage(const std::string& path){
    struct statvfs space{};
    if(path.empty()||statvfs(path.c_str(),&space)!=0||!space.f_frsize)return {};
    const uint64_t blocks=space.f_bavail,fragment=space.f_frsize;
    return {true,blocks>std::numeric_limits<uint64_t>::max()/fragment?
        std::numeric_limits<uint64_t>::max():blocks*fragment};
}
inline bool storage_allows(StorageAvailability state,uint64_t required){
    // Unsupported free-space queries do not manufacture a byte count. Real
    // writes still fail safely under the ordinary transactional file checks.
    return !state.known||state.bytes>=required;
}
// Current private generation is ~12 MiB, with bounded output and optional
// PCM sidecar. Reserve extra headroom for metadata, clusters and repair stage.
constexpr uint64_t native_catalog_storage_reserve=32u*1024u*1024u;
}
