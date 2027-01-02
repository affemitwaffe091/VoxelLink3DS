#include "gui_sprite_catalog.hpp"
#include "mod_texture.hpp"
#include <algorithm>
#include <cstring>
#include <memory>
#include <new>
namespace mc {namespace {
constexpr size_t compressed_cap=2*1024*1024,cache_cap=1024*1024;
constexpr const char* known[]={
#include "gui_sprite_paths_779.inc"
};
uint32_t le(const uint8_t* v,unsigned n){uint32_t r=0;for(unsigned i=0;i<n;++i)r|=uint32_t(v[i])<<(8*i);return r;}
bool allowed(std::string_view key){return std::binary_search(std::begin(known),std::end(known),key,[](const auto& a,const auto& b){return std::string_view(a)<std::string_view(b);});}
}
bool GuiSpriteCatalog::load(std::istream& in,uint32_t protocol){uint8_t h[12];if(protocol!=779||!in.read(reinterpret_cast<char*>(h),12)||std::memcmp(h,"VGU1",4)||le(h+4,4)!=protocol)return false;unsigned count=le(h+8,4);if(!count||count>sizeof(known)/sizeof(known[0]))return false;std::vector<Row> rows;std::vector<uint8_t> bytes;rows.reserve(count);
 for(unsigned i=0;i<count;++i){uint8_t m[6];if(!in.read(reinterpret_cast<char*>(m),6))return false;unsigned len=le(m,2);size_t n=le(m+2,4);if(!len||len>180||n<24||n>pack_png_max_bytes||n>compressed_cap-bytes.size())return false;std::string key(len,'\0');if(!in.read(key.data(),len)||!allowed(key)||(!rows.empty()&&key<=rows.back().key))return false;size_t off=bytes.size();bytes.resize(off+n);if(!in.read(reinterpret_cast<char*>(bytes.data()+off),n))return false;rows.push_back({std::move(key),uint32_t(off),uint32_t(n)});}
 if(in.peek()!=std::char_traits<char>::eof())return false;
 rows_.swap(rows);bytes_.swap(bytes);cache_.clear();cache_bytes_=0;clock_=0;return true;}
const GuiSprite* GuiSpriteCatalog::lookup(std::string_view name){auto it=std::lower_bound(rows_.begin(),rows_.end(),name,[](const Row& x,std::string_view n){return x.key<n;});if(it==rows_.end()||it->key!=name)return nullptr;size_t row=size_t(it-rows_.begin());for(auto& c:cache_)if(c.row==row){c.use=++clock_;return &c.sprite;}std::unique_ptr<ModelSheetPixels> decoded(new(std::nothrow) ModelSheetPixels);if(!decoded||!decode_model_sheet_png(bytes_.data()+it->offset,it->bytes,*decoded))return nullptr;size_t n=size_t(decoded->width)*decoded->height*4;while(!cache_.empty()&&(cache_.size()>=24||cache_bytes_+n>cache_cap)){auto old=std::min_element(cache_.begin(),cache_.end(),[](const Entry& a,const Entry& b){return a.use<b.use;});cache_bytes_-=old->sprite.rgba.size();cache_.erase(old);}Entry e;e.row=row;e.use=++clock_;e.sprite.width=decoded->width;e.sprite.height=decoded->height;e.sprite.rgba.assign(decoded->rgba.begin(),decoded->rgba.begin()+n);cache_bytes_+=n;cache_.push_back(std::move(e));return &cache_.back().sprite;}
}
