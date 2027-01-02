#include "launcher_mod_inspection.hpp"
#include "mod_library.hpp"
namespace mc {
void LauncherModInspectionJob::run(){
    report={};progress.bytes=0;progress.total=0;progress.error=ResourceError::none;
    progress.state=ResourceState::working;
    bool enabled=false,ok=false;
    if(!progress.cancel.load()&&local_package_enabled(root,filename,enabled)&&enabled){
        auto path=root+"/"+filename;
        const auto package=inspect_package(path,filename);
        if(package.valid&&(package.kind==PackageKind::fabric||package.kind==PackageKind::quilt||
            package.kind==PackageKind::forge||package.kind==PackageKind::neoforge)){
            NativeModAssetBundle bundle;
            ok=bundle.load(path,true,progress,report);
        }
    }
    if(progress.cancel.load()){report={};progress.state=ResourceState::cancelled;}
    else if(!ok){report={};progress.error=ResourceError::integrity;progress.state=ResourceState::failed;}
    else progress.state=ResourceState::complete;
    done.store(true,std::memory_order_release);
}
}
