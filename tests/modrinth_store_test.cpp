#include "modrinth_store.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){
    std::vector<StoreProject> p;
    assert(parse_store_projects(R"({"hits":[{"project_id":"Abc123","title":"Sample","project_type":"modpack"}]})",StoreKind::modpack,p)&&p.size()==1);
    assert(!parse_store_projects(R"({"hits":[{"project_id":"../bad","title":"Sample","project_type":"modpack"}]})",StoreKind::modpack,p)&&p.size()==1);
    auto hash=std::string(40,'a'),strong=std::string(128,'b');
    std::string body=R"([{"project_id":"Abc123","id":"Def123","version_type":"release","version_number":"1.0","game_versions":["26.4.1"],"files":[{"primary":true,"filename":"sample.mrpack","url":"https://cdn.modrinth.com/data/Abc123/versions/Def123/sample.mrpack","size":100,"hashes":{"sha1":")"+hash+R"(","sha512":")"+strong+R"("}}]}])";
    StoreFile f;assert(parse_store_file(body,p[0],StoreKind::modpack,f)&&f.size==100&&valid_store_file(f,StoreKind::modpack));
    assert(!valid_store_file(f,StoreKind::mod));
    auto bad=f;bad.url="https://cdn.modrinth.com.example.org/data/Abc123/versions/Def123/sample.mrpack";assert(!valid_store_file(bad,StoreKind::modpack));
    bad=f;bad.sha512.clear();assert(!valid_store_file(bad,StoreKind::modpack));
    bad=f;bad.url="https://cdn.modrinth.com/data/Abc123/versions/Def123/a/b.mrpack";assert(!valid_store_file(bad,StoreKind::modpack));
    bad=f;bad.url="https://cdn.modrinth.com/data/Abc123/versions/Def123/a%2fb.mrpack";assert(!valid_store_file(bad,StoreKind::modpack));
    bad=f;bad.url="https://cdn.modrinth.com/data/Abc123/versions/Def123/a%20b.mrpack";assert(valid_store_file(bad,StoreKind::modpack));
    bad=f;bad.size=store_file_cap+1;assert(!valid_store_file(bad,StoreKind::modpack));
    assert(!parse_store_file("[]",p[0],StoreKind::modpack,f)&&f.size==100);
    // A version filter is an exact capability selection, never an assertion
    // of native support. Dependencies must retain exact pinned versions.
    StoreFilter filter{"1.21.1","fabric"};
    auto v=body;v.replace(v.find("26.4.1"),6,"1.21.1");
    v.insert(v.find("\"files\""),"\"loaders\":[\"fabric\"],\"dependencies\":[{\"project_id\":\"Dep123\",\"version_id\":\"Pin123\",\"dependency_type\":\"required\"},{\"project_id\":\"Opt123\",\"dependency_type\":\"optional\"}],");
    assert(parse_store_file(v,p[0],StoreKind::modpack,f,filter)&&f.dependencies.size()==2&&f.game=="1.21.1");
    assert(!parse_store_file(v,p[0],StoreKind::modpack,f,{"1.21.1","forge"}));
    assert(!valid_store_filter({"../x","fabric"}));
    auto dep=f;dep.project="Dep123";dep.version="Pin123";dep.filename="d.jar";
    dep.url="https://cdn.modrinth.com/data/Dep123/versions/Pin123/d.jar";dep.dependencies.clear();
    auto lookup=[](void* c,const StoreDependency& dep,const StoreFilter&,StoreFile& out){
        auto* file=static_cast<StoreFile*>(c);if(dep.project!=file->project)return false;out=*file;return true;
    };
    StoreInstallPlan plan;
    assert(plan_store_dependencies(f,filter,lookup,&dep,plan)==StorePlanError::none&&plan.required.size()==2&&plan.optional.size()==1&&plan.bytes==200);
    assert(validate_store_plan(plan));
    assert(!validate_store_plan(plan,{{"Dep123","Old123"}}));
    assert(validate_store_plan(plan,{{"Dep123","Old123"}},true));
    assert(store_update_status({"Dep123","Pin123"},dep)==StoreUpdateStatus::current&&store_update_status({"Dep123","Old123"},dep)==StoreUpdateStatus::available);
    auto broken=plan;broken.required.erase(broken.required.begin());broken.bytes=100;assert(!validate_store_plan(broken));
    assert(store_destination_name(dep,StoreKind::mod)=="modrinth-Dep123-Pin123.jar");
    // Mismatching a pinned version, or an incompatible required dependency,
    // cannot change the prior valid plan.
    dep.version="Other";dep.url="https://cdn.modrinth.com/data/Dep123/versions/Other/d.jar";
    assert(plan_store_dependencies(f,filter,lookup,&dep,plan)==StorePlanError::invalid&&plan.required.size()==2);
    dep.version="Pin123";dep.url="https://cdn.modrinth.com/data/Dep123/versions/Pin123/d.jar";
    f.dependencies.push_back({"Dep123","Pin123","",StoreDependencyKind::incompatible});
    assert(plan_store_dependencies(f,filter,lookup,&dep,plan)==StorePlanError::conflict);
    puts("Modrinth project/version metadata, exact game version, hash and CDN policy PASS");
}
