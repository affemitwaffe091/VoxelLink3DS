#pragma once
#include "mod_skeletal_cache.hpp"
#include "mesh_jobs.hpp"
namespace mc {
// Single CPU resource worker services an exact-key mailbox. The owner never
// opens a JAR or decodes JSON/PNG during a render frame. One in-flight model
// and one ready result at most; ready output <=2MiB, cache <=4MiB separately.
using ModSkeletalPrepare=bool(*)(void*,const ModSkeletalAssetKey&,const std::atomic<bool>*,std::shared_ptr<const PreparedModSkeletalAsset>&);
enum class ModSkeletalPublish{idle,committed,blocked,stale,failed};
class ModSkeletalWorker {
 MeshQueueMutex mutex_;uint64_t epoch_=0;
 std::vector<ModSkeletalAssetKey> authorized_,pending_,failed_;
 ModSkeletalAssetKey active_key_{};bool active_=false,ready_failed_=false;
 std::shared_ptr<const PreparedModSkeletalAsset> ready_;
 std::atomic<bool> cancel_{true};
public:
 static constexpr size_t pending_cap=4,authorized_cap=64;
 // Begin only after earlier cancelled service has finished, and caller has
 // retired old GPU frame references. Exact compiled manifest keys only.
 bool begin(uint64_t epoch,std::vector<ModSkeletalAssetKey> authorized);
 bool enqueue(const ModSkeletalAssetKey&,uint64_t epoch);
 // Callable by the existing resource worker. Worker owns the archive handles
 // and callback; no locks held during decompression/model/texture preparation.
 bool service_one(ModSkeletalPrepare,void* context);
 // Owner cache only; retain one ready model if eviction is currently pinned.
 ModSkeletalPublish commit_ready(ModSkeletalCache&,uint64_t epoch);
 void cancel();
 bool busy();
};
}
