#include "effect_icon_catalog.hpp"
#include <cstring>
namespace mc { namespace {
struct Row{uint16_t id;const char* name;};constexpr Row rows[]={
#include "mob_effect_paths_779.inc"
};
static_assert(sizeof(rows)/sizeof(rows[0])==effect_icon_count_779);
uint16_t u16(const uint8_t* b){return uint16_t(b[0]|unsigned(b[1])<<8);}
uint32_t u32(const uint8_t* b){return uint32_t(u16(b))|(uint32_t(u16(b+2))<<16);}
}
std::string_view canonical_mob_effect_name_779(uint32_t id){return id<effect_icon_count_779&&rows[id].id==id?std::string_view(rows[id].name):std::string_view{};}
bool EffectIconCatalog::load(std::istream& in,uint32_t protocol){uint8_t h[10];if(protocol!=779||!in.read(reinterpret_cast<char*>(h),sizeof h)||std::memcmp(h,"VME1",4)||u32(h+4)!=protocol||u16(h+8)!=effect_icon_count_779)return false;std::vector<EffectIconPixels> next(effect_icon_count_779);for(uint16_t i=0;i<next.size();++i){uint8_t id[2];if(!in.read(reinterpret_cast<char*>(id),2)||u16(id)!=i||!in.read(reinterpret_cast<char*>(next[i].data()),next[i].size()))return false;}if(in.peek()!=EOF||in.bad())return false;sprites_.swap(next);return true;}
const EffectIconPixels* EffectIconCatalog::lookup_name(std::string_view name)const{for(auto& row:rows)if(name==row.name)return lookup_canonical_id(row.id);return nullptr;}
const EffectIconPixels* EffectIconCatalog::lookup_canonical_id(uint32_t id)const{return id<sprites_.size()?&sprites_[id]:nullptr;}
}
