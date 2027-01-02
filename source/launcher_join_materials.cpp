#include "launcher_join_materials.hpp"
#include "mod_library.hpp"
#include <new>
namespace mc {
void LauncherJoinMaterialPlan::run(){
    auto finish=[&](const std::string& message){error=message;ok=error.empty()&&!cancel.load();done.store(true,std::memory_order_release);};
    if(cancel.load()){finish("Preparation cancelled");return;}
    if(!verified_mapping){finish({});return;}
    if(paths.size()!=names.size()||paths.size()>launcher_local_pack_limit){finish("Invalid selected pack order");return;}
    assets=select_runtime_assets(version_root,legacy_root,&cancel);
    if(cancel.load()){finish("Preparation cancelled");return;}
    if(assets.root.empty()){finish("Game resources missing or invalid");return;}
    for(const auto& name:names){
        bool enabled=false;
        if(cancel.load()){finish("Preparation cancelled");return;}
        if(!local_package_enabled(package_root,name,enabled)||!enabled){finish("Selected pack missing or disabled; review selection");return;}
    }
    if(!paths.empty()){
        if(assets.managed){
            if(!load_selected_local_projection(paths,version_root,projection_parent,projected,&cancel)){finish(cancel.load()?"Preparation cancelled":"Review selected resource pack again before joining");return;}
        }else if(paths.size()!=1){finish("Native resources required for pack stack");return;}
    }
    const auto& visual_root=projected.visual_root.empty()?assets.root:projected.visual_root;
    const unsigned generation=projected.visual_root.empty()?assets.generation:projected.generation;
    const auto& expected_vft=projected.visual_root.empty()?assets.vft_sha256:projected.vft_sha256;
    if((assets.managed&&(!generation||expected_vft.size()!=64))||!prepare_visual_materials(visual_root,generation,&cancel,visual)){
        finish(cancel.load()?"Preparation cancelled":"Native terrain materials missing or invalid");return;
    }
    if(assets.managed&&visual->sha256!=expected_vft){visual.reset();finish("Native terrain changed after receipt verification");return;}
    finish(cancel.load()?"Preparation cancelled":"");
}
#ifdef __3DS__
bool LauncherJoinPreparation::start(bool mapping,const std::string& version,const std::string& legacy,const std::string& packages,
               const std::string& parent,const std::vector<std::string>& paths,const std::vector<std::string>& names){
    reap();if(thread_)return false;
    job_.reset(new(std::nothrow) LauncherJoinMaterialPlan);if(!job_)return false;
    job_->verified_mapping=mapping;job_->version_root=version;job_->legacy_root=legacy;job_->package_root=packages;
    job_->projection_parent=parent;job_->paths=paths;job_->names=names;
    pending_=true;thread_=threadCreate([](void* context){static_cast<LauncherJoinMaterialPlan*>(context)->run();},job_.get(),128*1024,0x33,0,false);
    if(!thread_){pending_=false;job_.reset();return false;}return true;
}
#endif
}
