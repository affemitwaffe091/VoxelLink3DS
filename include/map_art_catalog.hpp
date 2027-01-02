#pragma once
#include <cstdint>
#include <istream>
#include <string_view>
#include <vector>
namespace mc {
std::string_view canonical_map_decoration_name_779(uint32_t);
std::string_view canonical_map_decoration_asset_779(uint32_t);
struct MapSprite {unsigned width=0,height=0;std::vector<uint8_t> rgba;};
// Matching official local map backgrounds and actual decoration asset IDs.
// A server-specific registry must be resolved to a known name/asset_id by
// caller, never assume arbitrary dynamic numeric ids map to Vanilla entries.
class MapArtCatalog {
 MapSprite background_,checker_;std::vector<MapSprite> decorations_;
public:
 bool load(std::istream&,uint32_t expected_protocol);
 const MapSprite* background(bool checker=false)const{return decorations_.empty()?nullptr:checker?&checker_:&background_;}
 const MapSprite* decoration(std::string_view asset_id)const;
 const MapSprite* decoration_type(std::string_view registry_name)const;
 // Only canonical 779 IDs already validated/translated by the protocol adapter.
 const MapSprite* decoration_type_id(uint32_t id)const;
 size_t count()const{return decorations_.size();}
};
}
