#include "launcher_store_job.hpp"
#include "store_receipt.hpp"
#include "native_fabric_catalog.hpp"
#include "launcher_store_transaction.hpp"
#include <sys/stat.h>
#include <cerrno>
#include <algorithm>
namespace mc {
std::vector<StoreInstalledIdentity> active_store_identities(const std::vector<LocalPackage>& packages){
    std::vector<StoreInstalledIdentity> installed;installed.reserve(std::min<size_t>(packages.size(),local_package_cap));
    auto token=[](const std::string& value){return !value.empty()&&value.size()<=32&&std::all_of(value.begin(),value.end(),[](unsigned char c){return (c>='0'&&c<='9')||(c>='a'&&c<='z')||(c>='A'&&c<='Z');});};
    for(const auto& package:packages)if(package.enabled&&package.valid&&package.store_identity_verified&&token(package.store_project)&&token(package.store_version))
        installed.push_back({package.store_project,package.store_version});
    return installed;
}
namespace {
bool snapshot_relevant_packages(const std::string& root,const StoreInstallPlan& plan,const std::string& extra_project,const std::string& update_filename,const std::string& update_version,std::vector<LocalPackage>& output,std::string& why,bool active_required=true){
    why.clear();std::vector<LocalPackage> packages;
    struct stat st{};
    if(stat(root.c_str(),&st)!=0){if(errno==ENOENT){output.clear();return true;}why="Active package directory unavailable";return false;}
    if(!S_ISDIR(st.st_mode)||!scan_packages(root,packages,false,false)){why="Active package library unreadable or over budget";return false;}
    auto related=[&](const LocalPackage& package){
        if(package.store_project.empty())return false;
        if(!extra_project.empty()&&extra_project==package.store_project)return true;
        for(const auto& file:plan.required)if(file.project==package.store_project)return true;
        for(const auto& conflict:plan.incompatible)if((!conflict.project.empty()&&conflict.project==package.store_project)||
            (!conflict.version.empty()&&conflict.version==package.store_version))return true;
        return false;
    };
    uint64_t checked_bytes=0;constexpr uint64_t cap=512u*1024u*1024u;
    for(auto& package:packages){
        if(!related(package))continue;
        // An inactive archive is not part of dependency conflict verification,
        // and must not consume its hash budget. During an explicit update,
        // retain proof only for the selected source or exact planned targets
        // so the activation transaction can preserve their enablement.
        if(!package.enabled||!active_required){
            const bool exact_target=!extra_project.empty()&&
                ((package.store_project==extra_project&&package.store_version==update_version)||
                 std::any_of(plan.required.begin(),plan.required.end(),[&](const auto& file){return file.project==package.store_project&&file.version==package.store_version;}));
            if(package.filename!=update_filename&&!exact_target)continue;
        }
        StoreVerifiedReceipt metadata,verified;
        const bool candidate=package.valid&&package.store_receipt_present&&read_store_receipt(root,package.filename,metadata)&&metadata.project==package.store_project&&metadata.version==package.store_version;
        if(candidate&&metadata.bytes>cap-checked_bytes){why="Relevant archive verification exceeds storage budget";return false;}
        if(candidate){checked_bytes+=metadata.bytes;package.store_identity_verified=verify_store_receipt(root,package.filename,verified)&&verified.project==package.store_project&&verified.version==package.store_version;}
        if(!package.store_identity_verified&&package.enabled&&active_required){why="Unverified active archive: disable or reacquire";return false;}
    }
    output=std::move(packages);return true;
}
}
bool verify_relevant_active_store_identities(const std::string& root,const StoreInstallPlan& plan,std::vector<StoreInstalledIdentity>& output,std::string& why){
    std::vector<LocalPackage> snapshot;
    if(!snapshot_relevant_packages(root,plan,{},{},{},snapshot,why))return false;
    output=active_store_identities(snapshot);return true;
}
bool disable_uncommitted_store_archives(const std::string& root,const std::vector<LocalPackage>& before,const std::vector<std::string>& planned_names){
    bool safe=true;
    for(const auto& name:planned_names){
        if(name.empty()||std::any_of(before.begin(),before.end(),[&](const auto& prior){return prior.filename==name;}))continue;
        // Only normalized single-file names emitted by the verified planner.
        if(name.size()>180||name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-")!=name.npos||name.rfind("modrinth-",0)!=0){safe=false;continue;}
        struct stat st{};const auto path=root+"/"+name;
#ifdef __3DS__
        const int checked=stat(path.c_str(),&st);
#else
        const int checked=lstat(path.c_str(),&st);
#endif
        if(checked!=0){if(errno!=ENOENT)safe=false;continue;}
        bool enabled=false;
        if(!S_ISREG(st.st_mode)||!local_package_enabled(root,name,enabled)||(enabled&&!set_package_enabled(root,name,false)))safe=false;
    }
    return safe;
}
#ifdef __3DS__
namespace {
bool verify_reverse_set(const std::string& root,const StoreInstallPlan& plan,const std::vector<LocalPackage>& packages,bool allow_update,StoreLookupContext& lookup,std::string& why){
    const bool replacing=allow_update&&std::any_of(packages.begin(),packages.end(),[&](const auto& pkg){
        return pkg.enabled&&pkg.store_identity_verified&&std::any_of(plan.required.begin(),plan.required.end(),[&](const auto& f){return f.project==pkg.store_project&&f.version!=pkg.store_version;});
    });
    std::vector<StoreInstalledManifest> manifests;
    uint64_t checked=0;constexpr uint64_t cap=512u*1024u*1024u;
    for(const auto& pkg:packages){
        if(!pkg.enabled||pkg.store_project.empty()||pkg.filename.size()<4||pkg.filename.substr(pkg.filename.size()-4)!=".jar")continue;
        if(lookup.progress->cancel.load()){why="Dependency verification cancelled";return false;}
        StoreVerifiedReceipt receipt;
        const bool related=std::any_of(plan.required.begin(),plan.required.end(),[&](const auto& f){return f.project==pkg.store_project;});
        const bool metadata=read_store_receipt(root,pkg.filename,receipt)&&receipt.project==pkg.store_project&&receipt.version==pkg.store_version;
        if(!metadata||!pkg.valid){
            if(replacing||related){why="Unverified active archive: disable or reacquire";return false;}continue;
        }
        // Old unrelated VSR1 metadata does not force a network lookup during
        // a non-replacing install; exact known reverse metadata still checked.
        if(!replacing&&!related&&!receipt.dependencies_known)continue;
        if(receipt.bytes>cap-checked){why="Active dependency verification exceeds storage budget";return false;}
        checked+=receipt.bytes;
        if(!pkg.store_identity_verified&&!verify_store_receipt(root,pkg.filename,receipt)){
            if(replacing||related){why="Active archive identity changed; review library";return false;}continue;
        }
        StoreInstalledManifest manifest{{receipt.project,receipt.version,true},receipt.dependencies,receipt.dependencies_known};
        if(replacing&&!related&&!manifest.metadata_known){
            // Exact legacy receipt may retrieve reviewed existing version
            // metadata, never a newest-version substitution or guessed loader.
            StoreFile file;StoreDependency pinned;pinned.project=receipt.project;pinned.version=receipt.version;pinned.kind=StoreDependencyKind::required;
            if(lookup_store_dependency(&lookup,pinned,{receipt.game,receipt.loader},file)&&
               file.project==receipt.project&&file.version==receipt.version&&file.size==receipt.bytes&&file.sha1==receipt.sha1&&file.sha512==receipt.sha512){
                manifest.dependencies=std::move(file.dependencies);manifest.metadata_known=true;
            }
        }
        manifests.push_back(std::move(manifest));
    }
    const auto error=validate_store_reverse_dependencies(plan,manifests,allow_update);
    if(error==StorePlanError::none)return true;
    why=error==StorePlanError::unresolved?"Existing active dependency metadata unavailable":
        error==StorePlanError::conflict?"Update would break another active package dependency":"Active dependency verification refused";
    return false;
}
}
void LauncherStoreJob::run(){
    constexpr const char* ca="sdmc:/voxellink-auth-ca.pem";packages_before.clear();packages_after.clear();
    auto fail=[&](const std::string& why){dependency_note=why;dependency_checked=false;progress.error=ResourceError::integrity;progress.state=progress.cancel.load()?ResourceState::cancelled:ResourceState::failed;done.store(true,std::memory_order_release);};
    if(operation!=browse&&operation!=download_pack&&!recover_store_transaction(root)){fail("Interrupted package transaction needs storage recovery");return;}
    bool activate_update=true;
    if(operation==check_update||(operation==download&&update_mode)){
        StoreVerifiedReceipt current;
        if(update_filename.empty()||!verify_store_receipt(root,update_filename,current)||current.project!=update_identity.project||current.version!=update_identity.version){fail("Unverified update source; reacquire official archive");return;}
        if(!local_package_enabled(root,update_filename,activate_update)){fail("Update source enablement unavailable");return;}
        if(operation==check_update&&kind==StoreKind::mod&&!current.loader.empty())filter.loader=current.loader;
    }
    if(operation==download){
        std::string why;
        if(kind!=StoreKind::mod&&!update_mode){
            // Single archive staging can repair a legacy advisory identity.
            // Capture only names/enablement, not trust, for failure rollback.
            struct stat st{};
            if(stat(root.c_str(),&st)==0){if(!S_ISDIR(st.st_mode)||!scan_packages(root,packages_before,false,false)){fail("Package library unavailable");return;}}
            else if(errno!=ENOENT){fail("Package directory unavailable");return;}
        }
        if(kind==StoreKind::mod||update_mode){
            if(!snapshot_relevant_packages(root,install_plan,update_mode?file.project:std::string{},update_mode?update_filename:std::string{},update_mode?file.version:std::string{},packages_before,why,!update_mode||activate_update)){fail(why);return;}
            installed=active_store_identities(packages_before);
        }
        std::vector<std::string> planned_names,affected_projects;
        if(kind==StoreKind::mod){
            const bool active=!update_mode||activate_update;
            if(!validate_store_plan(install_plan,active?installed:std::vector<StoreInstalledIdentity>{},update_mode&&active)){fail("Conflicting active package versions; review again");return;}
            StoreLookupContext lookup{ca,&progress};
            if(active&&!verify_reverse_set(root,install_plan,packages_before,update_mode,lookup,why)){fail(why);return;}
            for(const auto& item:install_plan.required){planned_names.push_back(store_destination_name(item,kind));if(update_mode&&active)affected_projects.push_back(item.project);}
        }else{planned_names.push_back(store_destination_name(file,kind));if(update_mode&&activate_update)affected_projects.push_back(file.project);}
        if(progress.cancel.load()){fail("Package acquisition cancelled");return;}
        if(!begin_store_transaction(root,packages_before,planned_names,affected_projects)){fail("Cannot start recoverable package transaction");return;}
        const auto restore=[&](){
            const bool recovered=recover_store_transaction(root);
            if(!recovered)disable_uncommitted_store_archives(root,packages_before,planned_names);
            return recovered;
        };
        if(kind==StoreKind::mod)download_store_plan(install_plan,ca,root.c_str(),progress);
        else download_store_file(file,kind,ca,root.c_str(),progress);
        if(progress.state.load()!=ResourceState::complete||progress.cancel.load()){
            if(!restore())dependency_note="Incomplete archives retained; storage recovery pending";
        }else if(update_mode){
            if(!snapshot_relevant_packages(root,install_plan,file.project,update_filename,file.version,packages_after,why,activate_update)){
                const bool recovered=restore();
                fail(recovered?"Downloaded archives retained disabled; activation verification unavailable":"Downloaded archives retained; storage recovery pending");return;
            }
            // Main owns the explicit activation marker commit. Journal remains
            // pending until that succeeds or every prior marker is restored.
        }else if(!finish_store_transaction(root)){
            const bool recovered=restore();
            fail(recovered?"Archives retained disabled; transaction commit unavailable":"Archives retained; storage recovery pending");return;
        }
    }else if(operation==download_pack)download_pack_plan(pack_plan,ca,root,progress);
    else{
        bool ok=false;
        if(operation==resolve&&pinned_fabric_api){
            const auto selected=file;StoreLookupContext lookup{ca,&progress};
            StoreDependency pin;pin.project=fabric_api_project;pin.version=selected.version;
            ok=kind==StoreKind::mod&&selected.project==fabric_api_project&&filter.loader=="fabric"&&selected.game==filter.game&&
                valid_store_file(selected,kind)&&lookup_store_dependency(&lookup,pin,filter,file)&&file.project==selected.project&&
                file.version==selected.version&&file.title==selected.title&&file.sha1==selected.sha1&&file.sha512==selected.sha512&&file.size==selected.size;
        }else ok=operation==browse?browse_store(kind,ca,progress,projects,query,offset,filter):
             (operation==resolve||operation==check_update)&&resolve_store_file(project,kind,ca,progress,file,filter);
        if(ok&&operation==check_update){
            const auto comparison=store_update_status(update_identity,file);
            if(comparison==StoreUpdateStatus::invalid)ok=false;
            else update_current=comparison==StoreUpdateStatus::current;
        }
        if(ok&&!update_current&&(operation==resolve||operation==check_update)&&kind==StoreKind::mod){
            StoreLookupContext lookup{ca,&progress};
            const auto error=plan_store_dependencies(file,filter,lookup_store_dependency,&lookup,install_plan);
            std::string why;std::vector<LocalPackage> snapshot;
            const bool active=!update_mode||activate_update;
            dependency_checked=error==StorePlanError::none;
            if(dependency_checked&&active){
                dependency_checked=snapshot_relevant_packages(root,install_plan,{},{},{},snapshot,why);
                if(dependency_checked){
                    installed=active_store_identities(snapshot);
                    dependency_checked=validate_store_plan(install_plan,installed,update_mode)&&verify_reverse_set(root,install_plan,snapshot,update_mode,lookup,why);
                }
            }else if(dependency_checked)dependency_checked=validate_store_plan(install_plan);
            switch(error){
              case StorePlanError::none:dependency_note=dependency_checked?"Exact required closure verified":!why.empty()?why:"Conflicting active package versions";break;
              case StorePlanError::invalid:dependency_note="Invalid dependency metadata";break;
              case StorePlanError::unresolved:dependency_note="Required dependency unavailable";break;
              case StorePlanError::conflict:dependency_note="Dependency version conflict";break;
              case StorePlanError::cycle:dependency_note="Dependency cycle unsupported";break;
              case StorePlanError::budget:dependency_note="Dependency plan exceeds device limit";break;
            }
        }
        progress.state.store(progress.cancel.load()?ResourceState::cancelled:ok?ResourceState::complete:ResourceState::failed);
    }
    done.store(true,std::memory_order_release);
}
#endif
}
