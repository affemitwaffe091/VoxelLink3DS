#include "map_art_catalog.hpp"
#include <array>
#include <cstring>
namespace mc { namespace {
struct Row{uint16_t id;const char* registry;const char* asset;};constexpr Row rows[]={
#include "map_art_paths_779.inc"
};
uint32_t le(const uint8_t* v,unsigned n){uint32_t r=0;for(unsigned i=0;i<n;++i)r|=uint32_t(v[i])<<(8*i);return r;}
std::string_view vanilla(std::string_view name){if(name.substr(0,10)=="minecraft:")name.remove_prefix(10);else if(name.find(':')!=name.npos)return {};return name;}
bool read_sprite(std::istream& in,unsigned size,MapSprite& out){MapSprite s;s.width=s.height=size;s.rgba.resize(size_t(size)*size*4);if(!in.read(reinterpret_cast<char*>(s.rgba.data()),s.rgba.size()))return false;out=std::move(s);return true;}
}
std::string_view canonical_map_decoration_name_779(uint32_t id){for(auto& r:rows)if(r.id==id)return r.registry;return {};}
std::string_view canonical_map_decoration_asset_779(uint32_t id){for(auto& r:rows)if(r.id==id)return r.asset;return {};}
const MapSprite* MapArtCatalog::decoration_type_id(uint32_t id)const{for(unsigned i=0;i<decorations_.size();++i)if(rows[i].id==id)return &decorations_[i];return nullptr;}
bool MapArtCatalog::load(std::istream& in,uint32_t protocol){uint8_t h[10];if(protocol!=779||!in.read(reinterpret_cast<char*>(h),10)||std::memcmp(h,"VMA1",4)||le(h+4,4)!=protocol||le(h+8,2)!=std::size(rows))return false;MapSprite back,checker;std::vector<MapSprite> sprites(std::size(rows));if(!read_sprite(in,64,back)||!read_sprite(in,128,checker))return false;for(unsigned i=0;i<sprites.size();++i){uint8_t id[2];if(!in.read(reinterpret_cast<char*>(id),2)||le(id,2)!=rows[i].id||!read_sprite(in,8,sprites[i]))return false;}if(in.peek()!=std::char_traits<char>::eof())return false;background_=std::move(back);checker_=std::move(checker);decorations_.swap(sprites);return true;}
const MapSprite* MapArtCatalog::decoration(std::string_view asset)const{auto name=vanilla(asset);for(unsigned i=0;i<decorations_.size();++i)if(name==rows[i].asset)return &decorations_[i];return nullptr;}
const MapSprite* MapArtCatalog::decoration_type(std::string_view registry)const{auto name=vanilla(registry);for(unsigned i=0;i<decorations_.size();++i)if(name==rows[i].registry)return &decorations_[i];return nullptr;}
}
