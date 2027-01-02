#include "mod_skeletal_archive.hpp"
namespace mc {
bool prepare_verified_mod_skeletal_asset(const ModSkeletalAssetKey& key,const NativeModResourceArchive& archive,const std::atomic<bool>* cancel,std::shared_ptr<const PreparedModSkeletalAsset>& out){
 const auto* identity=archive.identity();if(!identity||identity->sha512!=key.archive_sha512)return false;
 return prepare_mod_skeletal_asset(key,[](const void* ctx,std::string_view path,size_t limit,std::vector<uint8_t>& bytes,const std::atomic<bool>* stop){return static_cast<const NativeModResourceArchive*>(ctx)->read(path,limit,bytes,stop);},&archive,cancel,out);
}
}
