#pragma once
#include <cstdint>
#include <istream>
#include <string>
#include <string_view>
#include <vector>
namespace mc {
struct GuiSprite {unsigned width=0,height=0;std::vector<uint8_t> rgba;};
// Matching authorized GUI resource PNGs are kept compressed and decoded only
// into a bounded cache. Lookup pointer borrowed until the next lookup/load.
class GuiSpriteCatalog {
 struct Row{std::string key;uint32_t offset=0,bytes=0;};
 struct Entry{size_t row=0;GuiSprite sprite;uint64_t use=0;};
 std::vector<Row> rows_;std::vector<uint8_t> bytes_;std::vector<Entry> cache_;size_t cache_bytes_=0;uint64_t clock_=0;
public:
 bool load(std::istream&,uint32_t protocol);
 const GuiSprite* lookup(std::string_view);
 size_t size()const{return rows_.size();}
 size_t compressed_bytes()const{return bytes_.size();}
 size_t storage_bytes()const{return bytes_.size()+cache_bytes_;}
};
}
