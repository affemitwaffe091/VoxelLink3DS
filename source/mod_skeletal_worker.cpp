#include "mod_skeletal_worker.hpp"
#include <algorithm>
namespace mc {
namespace {bool contains(const std::vector<ModSkeletalAssetKey>& keys,const ModSkeletalAssetKey& key){return std::find(keys.begin(),keys.end(),key)!=keys.end();}}
bool ModSkeletalWorker::begin(uint64_t epoch,std::vector<ModSkeletalAssetKey> authorized){
 if(!epoch||authorized.size()>authorized_cap)return false;
 for(size_t i=0;i<authorized.size();++i){if(!authorized[i].valid())return false;for(size_t k=0;k<i;++k)if(authorized[i]==authorized[k])return false;}
 std::lock_guard<MeshQueueMutex> lock(mutex_);if(active_||epoch<=epoch_)return false;
 authorized_=std::move(authorized);pending_.clear();failed_.clear();ready_.reset();ready_failed_=false;active_key_={};epoch_=epoch;cancel_.store(false);return true;
}
bool ModSkeletalWorker::enqueue(const ModSkeletalAssetKey& key,uint64_t epoch){
 std::lock_guard<MeshQueueMutex> lock(mutex_);
 if(cancel_.load()||epoch!=epoch_||!contains(authorized_,key)||contains(failed_,key)||contains(pending_,key)||((active_||ready_failed_)&&active_key_==key)||(ready_&&ready_->key==key)||pending_.size()>=pending_cap)return false;
 pending_.push_back(key);return true;
}
bool ModSkeletalWorker::service_one(ModSkeletalPrepare prepare,void* context){
 if(!prepare)return false;
 ModSkeletalAssetKey key;uint64_t epoch=0;
 {std::lock_guard<MeshQueueMutex> lock(mutex_);if(cancel_.load()||active_||ready_||ready_failed_||pending_.empty())return false;active_=true;epoch=epoch_;active_key_=std::move(pending_.front());pending_.erase(pending_.begin());key=active_key_;}
 std::shared_ptr<const PreparedModSkeletalAsset> asset;const bool ok=prepare(context,key,&cancel_,asset)&&asset&&asset->key==key&&asset->valid();
 {std::lock_guard<MeshQueueMutex> lock(mutex_);active_=false;if(cancel_.load()||epoch!=epoch_)return true;
  if(ok)ready_=std::move(asset);else{ready_failed_=true;failed_.push_back(key);}}
 return true;
}
ModSkeletalPublish ModSkeletalWorker::commit_ready(ModSkeletalCache& cache,uint64_t epoch){
 std::lock_guard<MeshQueueMutex> lock(mutex_);if(cancel_.load()||epoch!=epoch_||epoch!=cache.epoch())return ModSkeletalPublish::stale;
 if(ready_failed_){ready_failed_=false;return ModSkeletalPublish::failed;}
 if(!ready_)return ModSkeletalPublish::idle;
 if(ready_->resident_bytes>cache.budget()){failed_.push_back(ready_->key);ready_.reset();return ModSkeletalPublish::failed;}
 if(!cache.commit(ready_,epoch))return ModSkeletalPublish::blocked;
 ready_.reset();return ModSkeletalPublish::committed;
}
void ModSkeletalWorker::cancel(){std::lock_guard<MeshQueueMutex> lock(mutex_);cancel_.store(true);pending_.clear();authorized_.clear();failed_.clear();ready_.reset();ready_failed_=false;}
bool ModSkeletalWorker::busy(){std::lock_guard<MeshQueueMutex> lock(mutex_);return active_||ready_||ready_failed_||!pending_.empty();}
}
