#pragma once
#include "resource_download.hpp"
#include <string_view>
#include <vector>
namespace mc {
struct AppUpdateRelease {
    std::string tag,filename,url,sha256;
    uint32_t revision=0,size=0;
    bool newer(uint32_t current)const{return revision>current;}
};
enum class AppUpdateCheck{available,current,no_release,failed,cancelled};
// Anonymous official project release record. Only a stable, strictly named,
// digest-bearing CIA is offered; no executable code runs from metadata.
bool parse_app_update_release(std::string_view,AppUpdateRelease&);
bool verify_app_update_package(const std::string&,const AppUpdateRelease&);
struct AppUpdateHistory {AppUpdateRelease release;std::string package_path;};
// Persistent local integrity receipt from verified official metadata, not a
// publisher signature. Only exact previously staged packages can be listed.
bool record_staged_app_update(const std::string& root,const AppUpdateRelease&);
std::vector<AppUpdateHistory> list_staged_app_updates(const std::string& root);

#if defined(__3DS__) || defined(VOXELLINK_RESOURCE_CURL)
AppUpdateCheck check_app_update(ResourceProgress&,const char* ca,uint32_t current,AppUpdateRelease&);
void stage_app_update(ResourceProgress&,const char* ca,const std::string& root,const AppUpdateRelease&,std::string& staged_path);
#endif
}
