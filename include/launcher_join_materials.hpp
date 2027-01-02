#pragma once
#include "launcher_install.hpp"
#include "launcher_local_pack.hpp"
#include "prepared_visual_materials.hpp"
#include <atomic>
#include <memory>
#include <vector>
namespace mc {
// Only immutable SD inputs and the selected local archive order. Never holds
// account material, a Protocol, a World, a PICA object or an open login socket.
struct LauncherJoinMaterialPlan {
    bool verified_mapping=false;
    std::string version_root,legacy_root,package_root,projection_parent;
    std::vector<std::string> paths,names;
    RuntimeAssetSelection assets;
    NativeLayeredInstall projected;
    std::unique_ptr<PreparedVisualMaterials> visual;
    std::string error;
    std::atomic<bool> cancel{false},done{false};
    bool ok=false;
    void run();
    bool matches(bool verified,const std::string& packages,const std::string& parent,
                 const std::vector<std::string>& p,const std::vector<std::string>& n)const{
        return done.load(std::memory_order_acquire)&&!cancel.load()&&ok&&verified_mapping==verified&&
               package_root==packages&&projection_parent==parent&&paths==p&&names==n;
    }
};
}
#ifdef __3DS__
#include <3ds.h>
namespace mc {
class LauncherJoinPreparation {
    Thread thread_=nullptr;
    std::unique_ptr<LauncherJoinMaterialPlan> job_;
    bool pending_=false;
    void join(){if(thread_){threadJoin(thread_,UINT64_MAX);threadFree(thread_);thread_=nullptr;}}
public:
    ~LauncherJoinPreparation(){shutdown();}
    bool pending()const{return pending_;}
    void reap(){if(thread_&&!pending_&&job_->done.load(std::memory_order_acquire)){join();job_.reset();}}
    bool start(bool mapping,const std::string& version,const std::string& legacy,const std::string& packages,
               const std::string& parent,const std::vector<std::string>& paths,const std::vector<std::string>& names);
    void cancel(){if(job_)job_->cancel=true;pending_=false;reap();}
    std::unique_ptr<LauncherJoinMaterialPlan> take(){
        if(!pending_||!job_->done.load(std::memory_order_acquire))return {};
        join();pending_=false;return std::move(job_);
    }
    void shutdown(){cancel();join();job_.reset();}
};
}
#endif
