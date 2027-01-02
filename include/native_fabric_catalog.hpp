#pragma once
#include "resource_download.hpp"
#include "modrinth_store.hpp"
#include <string_view>
#include <vector>
namespace mc {
struct FabricLoaderVersion {std::string version;bool stable=false;};
struct FabricApiVersion {StoreFile file;bool stable=false;};
inline constexpr const char* fabric_api_project="P7dR8mSH";
bool parse_fabric_api_catalog(const std::string&,std::string_view game,std::vector<FabricApiVersion>&);
bool parse_fabric_loader_catalog(std::string_view bytes,std::string_view game,std::vector<FabricLoaderVersion>& out);
bool load_fabric_loader_catalog(const std::string& path,std::string_view game,std::vector<FabricLoaderVersion>& out);
#if defined(__3DS__) || defined(VOXELLINK_RESOURCE_CURL)
// Public compatibility metadata only. No Java library acquisition, execution,
// authentication, or claim that the selected loader is natively playable.
bool refresh_fabric_api_catalog(ResourceProgress&,const char* ca,std::string_view game,std::vector<FabricApiVersion>&);
void refresh_fabric_loader_catalog(ResourceProgress&,const char* ca,const std::string& path,std::string_view game,std::vector<FabricLoaderVersion>&);
#endif
}
