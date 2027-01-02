#pragma once
#include "texture_override.hpp"
#include "item_icons.hpp"
#include <string>
#include <set>
namespace mc {
struct NativePackTile {uint32_t id;std::string path;};
struct NativePackIcon {uint32_t item;uint8_t kind;std::string path;};
struct NativePackCatalog {
    std::string base_sha256;
    uint32_t tile_count=0;
    std::vector<NativePackTile> tiles;
    std::vector<NativePackIcon> icons;
};
bool load_native_pack_catalog(std::istream&,NativePackCatalog&);
struct NativePackReport {
    unsigned replaced=0,unchanged=0,unsupported=0,other=0;
};
constexpr const char* native_pack_base_sha256="a95db8ed2578df39d28c12c3f3335dac05182f3d30b02df4b2b9b0bf2a2087d3";
// Only texture data; no archive extraction, Java, or server acknowledgements.
// Exact catalog identity and same alpha class. Caller owns the base stream.
// False leaves patch and report unchanged.
bool build_native_pack_patch(const std::string& zip,std::istream& base,TextureOverridePatch&,NativePackReport&,bool include_unchanged=false,ItemIconOverlay* icons=nullptr,const std::set<std::string>* extra=nullptr,const NativePackCatalog* generated=nullptr);
}
