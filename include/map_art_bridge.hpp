#pragma once
#include "map_art_catalog.hpp"
#include "map_visuals.hpp"
namespace mc {
inline bool map_art_background(bool checker,MapSpriteView& out,const void* context){
 if(!context)return false;
 const auto* sprite=static_cast<const MapArtCatalog*>(context)->background(checker);if(!sprite)return false;
 out={sprite->rgba.data(),sprite->rgba.size(),sprite->width,sprite->height};return true;
}
inline bool map_art_decoration(uint32_t type,MapSpriteView& out,const void* context){
 if(!context)return false;
 const auto* sprite=static_cast<const MapArtCatalog*>(context)->decoration_type_id(type);if(!sprite)return false;
 out={sprite->rgba.data(),sprite->rgba.size(),sprite->width,sprite->height};return true;
}
}
