#include "launcher_package_update.hpp"
#include <cassert>
#include <cstdio>
#include <map>
using namespace mc;
StoreFile file(const char* project,const char* version){
    StoreFile f;f.project=project;f.version=version;f.filename="asset.jar";
    f.url="https://cdn.modrinth.com/data/"+f.project+"/versions/"+f.version+"/asset.jar";
    f.sha1=std::string(40,'a');f.sha512=std::string(128,'b');f.size=100;f.game="1.21.1";f.loader="fabric";f.loaders={"fabric"};return f;
}
LocalPackage package(const StoreFile& f,bool enabled,bool verified=true){
    LocalPackage p;p.filename=store_destination_name(f,StoreKind::mod);assert(!p.filename.empty());
    p.kind=PackageKind::fabric;p.valid=true;p.enabled=enabled;p.store_project=f.project;p.store_version=f.version;
    p.store_receipt_present=verified;p.store_identity_verified=verified;return p;
}
struct Markers{std::map<std::string,bool> states;std::string fail_once;};
bool write(void* ctx,const std::string& filename,bool enabled){
    auto& m=*static_cast<Markers*>(ctx);
    if(filename==m.fail_once){m.fail_once.clear();return false;}
    if(!m.states.count(filename))return false;
    m.states[filename]=enabled;return true;
}
Markers state(const std::vector<LocalPackage>& packages){
    Markers m;for(auto& p:packages)m.states[p.filename]=p.enabled;return m;
}
int main(){
    const auto root=file("Root","R2"),dep=file("Dep","D2");
    StoreInstallPlan install;install.required={dep,root};
    const auto old_root=package(file("Root","R1"),true);
    const auto old_dep=package(file("Dep","D1"),true),older_dep=package(file("Dep","D0"),true);
    const auto disabled_dep=package(file("Dep","D00"),false);
    const auto new_root=package(root,true),new_dep=package(dep,true);
    const std::vector<LocalPackage> before={old_root,old_dep,older_dep,disabled_dep};
    auto after=before;after.push_back(new_root);after.push_back(new_dep);
    auto plan=plan_store_activation(root,StoreKind::mod,install,before,after,true);
    assert(plan.error==StoreActivationError::none&&plan.superseded.size()==3);
    auto m=state(after);auto result=apply_store_activation(plan,write,&m);
    assert(result.applied&&!m.states[old_root.filename]&&!m.states[old_dep.filename]&&!m.states[older_dep.filename]&&!m.states[disabled_dep.filename]&&m.states[new_root.filename]&&m.states[new_dep.filename]);
    // Failure while deactivating an old active version leaves all old markers
    // intact and newly downloaded archives disabled, not silently active.
    m=state(after);m.fail_once=old_dep.filename;result=apply_store_activation(plan,write,&m);
    assert(!result.applied&&result.rollback_ok&&m.states[old_root.filename]&&m.states[old_dep.filename]&&m.states[older_dep.filename]&&!m.states[disabled_dep.filename]&&!m.states[new_root.filename]&&!m.states[new_dep.filename]);
    // Updating a disabled root retains unrelated and existing active versions.
    auto inactive_before=before;inactive_before[0].enabled=false;
    auto inactive_after=inactive_before;inactive_after.push_back(new_root);inactive_after.push_back(new_dep);
    auto inactive=plan_store_activation(root,StoreKind::mod,install,inactive_before,inactive_after,true,false);
    assert(inactive.error==StoreActivationError::none&&inactive.superseded.empty());
    m=state(inactive_after);result=apply_store_activation(inactive,write,&m);
    assert(result.applied&&!m.states[old_root.filename]&&m.states[old_dep.filename]&&!m.states[new_root.filename]&&!m.states[new_dep.filename]);
    // Unverified active archive identity cannot supersede a prior version.
    auto invalid=after;invalid[1].store_identity_verified=false;
    plan=plan_store_activation(root,StoreKind::mod,install,before,invalid,true);
    assert(plan.error==StoreActivationError::missing_receipt);m=state(invalid);result=apply_store_activation(plan,write,&m);
    assert(!result.applied&&!m.states[new_root.filename]&&!m.states[new_dep.filename]&&m.states[old_dep.filename]);
    // The disabled archive does not create an active conflict on normal installation.
    auto only_disabled=std::vector<LocalPackage>{disabled_dep};auto normal_after=only_disabled;
    normal_after.push_back(new_root);normal_after.push_back(new_dep);
    plan=plan_store_activation(root,StoreKind::mod,install,only_disabled,normal_after,false);
    assert(plan.error==StoreActivationError::none&&plan.superseded.empty());
    // Selected root digest must match the actual reviewed closure.
    auto altered=root;altered.sha512=std::string(128,'c');
    assert(plan_store_activation(altered,StoreKind::mod,install,only_disabled,normal_after,false).error==StoreActivationError::invalid);
    puts("Verified archive marker transaction: superseded multiple active versions, disabled source preservation, rollback disables new and preserves old PASS");
}
