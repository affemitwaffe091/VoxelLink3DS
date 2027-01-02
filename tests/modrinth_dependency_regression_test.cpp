#include "modrinth_store.hpp"
#include <cassert>
#include <cstdio>
#include <map>
using namespace mc;
StoreFile file(const char* project,const char* version,const char* loader){StoreFile f;f.project=project;f.version=version;f.filename="asset.jar";f.url="https://cdn.modrinth.com/data/"+f.project+"/versions/"+f.version+"/asset.jar";f.sha1=std::string(40,'a');f.sha512=std::string(128,'b');f.size=100;f.game="1.21.1";f.loader=loader;f.loaders={loader};return f;}
StoreDependency req(const char* p,const char* v=""){return {p,v,"",StoreDependencyKind::required};}
struct Fixture {std::map<std::string,std::vector<StoreFile>> files;std::vector<std::string> seen;bool honor_loader=true;};
bool lookup(void* context,const StoreDependency& dep,const StoreFilter& f,StoreFile& out){auto& x=*static_cast<Fixture*>(context);x.seen.push_back(f.loader);auto i=x.files.find(dep.project);if(i==x.files.end())return false;for(auto& file:i->second)if((dep.version.empty()||dep.version==file.version)&&(!x.honor_loader||file.loader==f.loader)){out=file;return true;}return false;}
std::string metadata(const char* loader){return std::string("[{\"project_id\":\"Root\",\"id\":\"R1\",\"version_type\":\"release\",\"version_number\":\"1\",\"game_versions\":[\"1.21.1\"],\"loaders\":[\"")+loader+"\"],\"dependencies\":[{\"project_id\":\"Dep\",\"dependency_type\":\"required\"}],\"files\":[{\"primary\":true,\"filename\":\"asset.jar\",\"url\":\"https://cdn.modrinth.com/data/Root/versions/R1/asset.jar\",\"size\":100,\"hashes\":{\"sha1\":\""+std::string(40,'a')+"\",\"sha512\":\""+std::string(128,'b')+"\"}}]}]";}
int main(){
    const StoreFilter any{"1.21.1",""},fabric{"1.21.1","fabric"};StoreFile root;
    assert(parse_store_file(metadata("fabric"),{"Root","","","",""},StoreKind::mod,root,any)&&root.loader=="fabric"&&root.loaders==std::vector<std::string>{"fabric"});
    Fixture x;x.files["Dep"]={file("Dep","D1","forge")};x.honor_loader=false;StoreInstallPlan plan;
    // Regression: even when lookup erroneously returns a Forge-only child for
    // Any-loader search, the actual Fabric root constrains its descendants.
    assert(plan_store_dependencies(root,any,lookup,&x,plan)!=StorePlanError::none&&plan.required.empty()&&x.seen==std::vector<std::string>{"fabric"});
    root.loaders={"fabric","forge"};x.seen.clear();x.honor_loader=true;
    assert(plan_store_dependencies(root,any,lookup,&x,plan)==StorePlanError::none&&plan.required.size()==2&&plan.required[0].loader=="forge"&&plan.required[1].loader=="forge");
    assert(x.seen==std::vector<std::string>({"fabric","forge"})&&validate_store_plan(plan));
    auto mixed=plan;mixed.required[0].loaders={"fabric"};mixed.required[0].loader="fabric";assert(!validate_store_plan(mixed));
    // Explicit Fabric may not fall back to Forge even if root supports both.
    assert(plan_store_dependencies(root,fabric,lookup,&x,plan)!=StorePlanError::none);
    // Disabled versions are retained on disk but ignored by active conflict checks.
    assert(validate_store_plan(plan,{{"Dep","Old1",false},{"Dep","Old2",false}}));
    assert(!validate_store_plan(plan,{{"Dep","Old1",true},{"Dep","Old2",false}}));
    assert(!validate_store_plan(plan,{{"Dep","D1",true},{"Dep","Old2",true}}));
    assert(validate_store_plan(plan,{{"Dep","Old1",true},{"Dep","Old2",true}},true));
    auto incompatible=plan;incompatible.required.back().dependencies.push_back({"Other","V2","",StoreDependencyKind::incompatible});
    assert(validate_store_plan(incompatible,{{"Other","V1",true},{"Other","V2",false}}));
    assert(!validate_store_plan(incompatible,{{"Other","V1",false},{"Other","V2",true}}));
    // Diamond unpinned + pinned dependency; later exact constraint causes a
    // bounded replan, not mixed active versions or arbitrary latest substitution.
    root=file("Root","R1","fabric");root.dependencies={req("A"),req("B")};auto a=file("A","A1","fabric"),b=file("B","B1","fabric");a.dependencies={req("Dep")};b.dependencies={req("Dep","Old1")};
    x.files={{"A",{a}},{"B",{b}},{"Dep",{file("Dep","D1","fabric"),file("Dep","Old1","fabric")}}};
    assert(plan_store_dependencies(root,any,lookup,&x,plan)==StorePlanError::none&&plan.required.size()==4&&plan.required.front().version=="Old1"&&validate_store_plan(plan));
    b.dependencies={req("Dep","D1")};a.dependencies={req("Dep","Old1")};x.files["A"]={a};x.files["B"]={b};assert(plan_store_dependencies(root,any,lookup,&x,plan)==StorePlanError::conflict);
    root.dependencies={{"","","unknown.jar",StoreDependencyKind::incompatible}};assert(plan_store_dependencies(root,any,lookup,&x,plan)==StorePlanError::unresolved);
    // Existing active unrelated root pinned to older dependency version must
    // remain satisfiable after an explicit replacement, not silently break.
    StoreInstallPlan upgrade;upgrade.required={file("Dep","New","fabric")};upgrade.bytes=100;
    StoreInstalledManifest old{{"Dep","Old",true},{},true},other{{"Other","V1",true},{req("Dep","Old")},true};
    assert(validate_store_reverse_dependencies(upgrade,{old,other},true)==StorePlanError::conflict);
    other.identity.enabled=false;assert(validate_store_reverse_dependencies(upgrade,{old,other},true)==StorePlanError::none);
    other.identity.enabled=true;other.dependencies={req("Dep")};assert(validate_store_reverse_dependencies(upgrade,{old,other},true)==StorePlanError::none);
    other.dependencies={{"","Old","",StoreDependencyKind::required}};assert(validate_store_reverse_dependencies(upgrade,{old,other},true)==StorePlanError::conflict);
    other.dependencies={{"Dep","New","",StoreDependencyKind::incompatible}};assert(validate_store_reverse_dependencies(upgrade,{old,other},true)==StorePlanError::conflict);
    other.metadata_known=false;assert(validate_store_reverse_dependencies(upgrade,{old,other},true)==StorePlanError::unresolved);
    assert(validate_store_reverse_dependencies(upgrade,{other},false)==StorePlanError::none); // no replacement; no unrelated metadata query required
    puts("Modrinth actual loader inheritance, multi-loader coherent fallback, disabled/active versions, pinned diamond and unsupported file-only conflict PASS");
}
