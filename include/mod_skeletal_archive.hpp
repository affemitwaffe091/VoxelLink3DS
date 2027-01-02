#pragma once
#include "mod_skeletal_cache.hpp"
#include "native_mod_resource_archive.hpp"
namespace mc {
// Bind worker parser to exact verified archive identity. Caller supplies an
// independently validated native compatibility manifest digest/model binding.
bool prepare_verified_mod_skeletal_asset(const ModSkeletalAssetKey&,const NativeModResourceArchive&,const std::atomic<bool>*,std::shared_ptr<const PreparedModSkeletalAsset>&);
}
