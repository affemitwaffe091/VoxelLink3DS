#pragma once
#include "resource_download.hpp"
#include <vector>
#include <string>
namespace mc {
struct PackAsset {std::string path,url,sha1,sha512;uint32_t size=0;};
struct PackOverride {
    std::string source,path;
    uint32_t size=0,crc32=0;
};
struct PackPlan {
    std::vector<PackAsset> files;
    std::vector<PackOverride> overrides;
    std::string game,loader,loader_version,archive;
    uint32_t override_bytes=0;
    unsigned skipped_overrides=0;
    uint32_t bytes=0;
    unsigned optional=0,server_only=0,unsupported=0;
};
bool parse_pack_plan(const std::string&,PackPlan&,const std::string& game="26.4.1",bool include_optional=false);
bool read_pack_plan(const std::string& archive,PackPlan&,const std::string& game="26.4.1",bool include_optional=false);
// Inspect and stage inert client/shared configuration overrides into a new
// private directory. No active mod code, script, binary or arbitrary extraction.
// Refuse traversal, symlinks, case-fold/prefix collisions and duplicate paths.
bool inspect_pack_overrides(const std::string& archive,std::vector<PackOverride>&,uint32_t& bytes,unsigned& skipped);
bool stage_pack_overrides(const PackPlan&,const std::string& fresh_root,ResourceProgress&);
#if defined(__3DS__) || defined(VOXELLINK_RESOURCE_CURL)
void download_pack_plan(const PackPlan&,const char* ca,const std::string& root,ResourceProgress&);
#endif
}
