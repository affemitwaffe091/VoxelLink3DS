#pragma once
#include "block_entity_visuals.hpp"
#include <array>
#include <istream>
namespace mc {
using BannerTile=std::array<std::uint8_t,16*16*4>;
enum class BannerComposeStatus {ok,unknown,invalid};
// Exact local state report binding, not inferred from banner pattern or color.
class BannerDyeTable {
public:
 bool load(std::istream&,std::uint32_t expected_protocol);
 const char* dye(std::uint32_t state)const;
 int facing(std::uint32_t state)const;
 std::size_t count()const{return rows_.size();}
private:
 struct Row{std::uint16_t state;std::uint8_t dye,direction=255;};
 std::vector<Row> rows_;
};
class BannerPatternCatalog {
public:
 bool load(std::istream&,std::uint32_t expected_protocol);
 std::size_t patterns()const{return patterns_.size();}
 std::uint64_t generation()const{return generation_;}
 BannerComposeStatus compose(std::string_view dye,const BannerVisual&,BannerTile&)const;
 BannerComposeStatus compose_side(std::string_view dye,const BannerVisual&,bool back,BannerTile&)const;
 bool has_back()const{return has_back_;}
private:
 friend class BannerTileCache;
 struct Pattern{std::string id;std::array<BannerTile,2> pixels;};
 struct Dye{std::string id;std::array<std::uint8_t,3> rgb;};
 std::vector<Pattern> patterns_;std::array<Dye,16> dyes_{};std::array<BannerTile,2> base_{};bool has_back_=false;
 std::uint64_t generation_=0;
 BannerComposeStatus key(std::string_view,const BannerVisual&,bool back,std::vector<std::uint8_t>&)const;
 BannerTile compose_key(const std::vector<std::uint8_t>&)const;
};
struct BannerCacheStats {std::size_t entries=0,hits=0,misses=0,evictions=0;};
// CPU-only cache; immutable output copied to caller. No atlas slot is owned.
// Caller must allocate a unique dynamic tile, fence GPU retirement, upload
// its exact 16px RGBA+gutters and invalidate affected meshes before use.
class BannerTileCache {
public:
 static constexpr std::size_t capacity=32;
 BannerComposeStatus resolve(const BannerPatternCatalog&,std::string_view,const BannerVisual&,BannerTile&);
 BannerComposeStatus resolve_side(const BannerPatternCatalog&,std::string_view,const BannerVisual&,bool back,BannerTile&);
 BannerCacheStats stats()const{return {entries_.size(),hits_,misses_,evictions_};}
 void clear();
private:
 struct Entry{std::vector<std::uint8_t> key;BannerTile tile;};
 const BannerPatternCatalog* catalog_=nullptr;std::uint64_t generation_=0;
 std::vector<Entry> entries_;
 std::size_t hits_=0,misses_=0,evictions_=0;
};
}
