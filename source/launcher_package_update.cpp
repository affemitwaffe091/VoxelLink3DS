#include "launcher_package_update.hpp"
#include <algorithm>
#include <map>
#include <set>
namespace mc {
StoreActivationPlan plan_store_activation(const StoreFile& root,StoreKind kind,const StoreInstallPlan& install,
    const std::vector<LocalPackage>& before,const std::vector<LocalPackage>& after,bool allow_update,bool activate){
    StoreActivationPlan out;
    if(before.size()>local_package_cap||after.size()>local_package_cap)return out;
    std::map<std::string,std::pair<std::string,std::string>> targets; // project => version, exact filename
    auto add=[&](const StoreFile& file){
        const auto name=store_destination_name(file,kind);
        if(file.project.empty()||file.version.empty()||name.empty())return false;
        return targets.emplace(file.project,std::make_pair(file.version,name)).second;
    };
    if(kind==StoreKind::mod){
        if(install.required.empty()||install.required.size()>local_package_cap)return out;
        for(const auto& file:install.required)if(!add(file))return out;
        auto found=targets.find(root.project);
        if(found==targets.end()||found->second.first!=root.version||found->second.second!=store_destination_name(root,kind))return out;
        const auto root_file=std::find_if(install.required.begin(),install.required.end(),[&](const auto& f){return f.project==root.project;});
        if(root_file==install.required.end()||root_file->sha1!=root.sha1||root_file->sha512!=root.sha512)return out;
    }else if(!add(root))return out;
    std::set<std::string> seen;
    auto prior=[&](const std::string& filename)->const LocalPackage*{
        auto it=std::find_if(before.begin(),before.end(),[&](const auto& p){return p.filename==filename;});
        return it==before.end()?nullptr:&*it;
    };
    out.error=StoreActivationError::none;
    // Stage exact newly downloaded target archives for safe rollback first,
    // even if another package creates a conflict.
    for(const auto& [project,target]:targets){
        const auto& [version,filename]=target;
        auto found=std::find_if(after.begin(),after.end(),[&](const auto& p){return p.filename==filename;});
        if(found==after.end()){out.error=StoreActivationError::missing_receipt;continue;}
        const auto* old=prior(filename);
        const bool verified=found->valid&&found->store_identity_verified&&found->store_project==project&&found->store_version==version;
        if(!verified)out.error=StoreActivationError::missing_receipt;
        // Exact generated archive path only. Never infer identity from a
        // filename for activation; invalid target may only be left disabled.
        const bool previous_enabled=old&&old->enabled;
        out.changes.push_back({filename,found->enabled,activate||previous_enabled,previous_enabled});
        if(verified)out.selected.push_back(filename);
    }
    for(const auto& package:after){
        if(!seen.insert(package.filename).second){out.error=StoreActivationError::invalid;continue;}
        if(!activate||!package.enabled||package.store_project.empty())continue;
        auto target=targets.find(package.store_project);
        if(target==targets.end()||package.filename==target->second.second)continue;
        if(!package.valid||!package.store_identity_verified){out.error=StoreActivationError::missing_receipt;continue;}
        if(package.store_version==target->second.first||!allow_update){out.error=StoreActivationError::conflict;continue;}
        const auto* old=prior(package.filename);
        if(!old||!old->enabled||!old->store_identity_verified||
           old->store_project!=package.store_project||old->store_version!=package.store_version){
            out.error=StoreActivationError::conflict;continue;
        }
        out.changes.push_back({package.filename,true,false,true});out.superseded.push_back(package.filename);
    }
    // Old active archives are disabled before any newly selected archive is
    // enabled. Disabled old versions are retained untouched.
    std::stable_sort(out.changes.begin(),out.changes.end(),[](const auto& a,const auto& b){return a.target_enabled<b.target_enabled;});
    return out;
}
bool rollback_store_activation(const StoreActivationPlan& plan,StoreMarkerWrite write,void* context){
    if(!write)return false;
    bool ok=true;
    for(auto it=plan.changes.rbegin();it!=plan.changes.rend();++it)ok=write(context,it->filename,it->rollback_enabled)&&ok;
    return ok;
}
StoreActivationResult apply_store_activation(const StoreActivationPlan& plan,StoreMarkerWrite write,void* context){
    if(!write)return {};
    if(plan.error!=StoreActivationError::none)return {false,rollback_store_activation(plan,write,context)};
    for(const auto& change:plan.changes){
        if(change.current_enabled!=change.target_enabled&&!write(context,change.filename,change.target_enabled))
            return {false,rollback_store_activation(plan,write,context)};
    }
    return {true,true};
}
}
