#pragma once
#include "mod_skeletal_model.hpp"
#include <atomic>
#include <memory>
namespace mc {
// Exact generated compatibility manifest and verified archive identity. The
// module supplies factual model/resource selection; no inferred mod binding.
struct ModSkeletalAssetKey {
 uint32_t protocol=0;std::string manifest_sha256,archive_sha512,geometry_path,geometry_id,animation_path,texture_path;
 std::vector<std::string> clips;SkeletonDialect dialect=SkeletonDialect::bedrock;uint32_t numeric_queries=0;
 bool operator==(const ModSkeletalAssetKey&)const;
 bool valid()const;
};
// Reader is bound to the exact already-authorized verified archive by the
// caller (NativeModResourceArchive); no archive paths from model JSON.
using ModSkeletalAssetRead=bool (*)(const void*,std::string_view,size_t,std::vector<uint8_t>&,const std::atomic<bool>*);
struct PreparedModSkeletalAsset {
 ModSkeletalAssetKey key;ModSkeletalModel model;std::vector<ModSkeletalClip> clips;ModSkeletalTexture texture;size_t resident_bytes=0;
 const ModSkeletalClip* clip(std::string_view exact)const noexcept;
 bool valid()const;
};
// Worker-only CPU. Bounded scratch, exact dimension PNG, cancel between
// phases, transactional output. No sync GPU or native game state mutation.
bool prepare_mod_skeletal_asset(const ModSkeletalAssetKey&,ModSkeletalAssetRead,const void*,const std::atomic<bool>*,std::shared_ptr<const PreparedModSkeletalAsset>&);
class ModSkeletalCache {
 struct Entry {uint64_t used=0;std::shared_ptr<const PreparedModSkeletalAsset> asset;};
 std::vector<Entry> entries_;uint64_t epoch_=0,serial_=0;size_t resident_=0,budget_=0;
public:
 static constexpr size_t max_entries=4,default_budget=4u*1024u*1024u,max_single=2u*1024u*1024u;
 explicit ModSkeletalCache(size_t budget=default_budget):budget_(budget>default_budget?default_budget:budget){}
 // Epoch increment on registry/world/dependency changes; pinned outputs must
 // be released by owner before eviction. Old worker completions fail closed.
 bool begin(uint64_t epoch);
 std::shared_ptr<const PreparedModSkeletalAsset> find(const ModSkeletalAssetKey&,uint64_t epoch);
 bool commit(std::shared_ptr<const PreparedModSkeletalAsset>,uint64_t epoch);
 size_t resident_bytes()const noexcept{return resident_;}
 size_t entries()const noexcept{return entries_.size();}
 size_t budget()const noexcept{return budget_;}
 uint64_t epoch()const noexcept{return epoch_;}
};
}
