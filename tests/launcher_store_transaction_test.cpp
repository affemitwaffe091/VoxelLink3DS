#include "launcher_store_transaction.hpp"
#include <cassert>
#include <fstream>
#include <filesystem>
#include <cstdio>
using namespace mc;
int main(int argc,char** argv){
    assert(argc==2);std::string root=argv[1],old="modrinth-A-Old.jar",keep="modrinth-A-Disabled.jar",target="modrinth-A-New.jar";
    auto create=[&](const std::string& name){std::ofstream f(root+"/"+name);f<<"neutral";};
    create(old);create(keep);assert(set_package_enabled(root,keep,false));
    LocalPackage a,b;a.filename=old;a.enabled=true;a.store_identity_verified=true;a.store_project="A";
    b.filename=keep;b.enabled=false;b.store_identity_verified=true;b.store_project="A";
    assert(begin_store_transaction(root,{a,b},{target,keep},{"A"}));
    create(target);assert(set_package_enabled(root,old,false)&&set_package_enabled(root,keep,true));
    assert(recover_store_transaction(root));
    bool enabled=false;assert(local_package_enabled(root,old,enabled)&&enabled);
    assert(local_package_enabled(root,keep,enabled)&&!enabled);
    assert(local_package_enabled(root,target,enabled)&&!enabled);
    LocalPackage c;c.filename=target;c.enabled=false;c.store_identity_verified=true;c.store_project="A";
    assert(begin_store_transaction(root,{a,b,c},{target},{"A"}));assert(set_package_enabled(root,old,false)&&set_package_enabled(root,target,true));
    const auto invalid_marker=root+"/.voxellink-disabled/"+target;
    {std::ofstream f(invalid_marker);f<<"invalid";}
    assert(!recover_store_transaction(root)&&local_package_enabled(root,old,enabled)&&!enabled);
    std::filesystem::remove(invalid_marker);
    assert(recover_store_transaction(root)&&local_package_enabled(root,old,enabled)&&enabled);
    assert(begin_store_transaction(root,{a,b,c},{target},{"A"}));assert(set_package_enabled(root,old,false)&&set_package_enabled(root,target,true));
    assert(finish_store_transaction(root)&&recover_store_transaction(root));
    assert(local_package_enabled(root,old,enabled)&&!enabled&&local_package_enabled(root,target,enabled)&&enabled);
    const auto stage=root+"/.voxellink-store-activation.pending.part";
    {std::ofstream f(stage);f<<"torn";}assert(recover_store_transaction(root)&&std::filesystem::exists(stage+".retained-1"));
    const auto published=root+"/.voxellink-store-activation.pending";
    {std::ofstream f(published);f<<"invalid published";}assert(!recover_store_transaction(root)&&std::filesystem::exists(published));
    assert(!begin_store_transaction(root,{a,b,c},{target},{"A"}));
    puts("Durable package marker recovery restores exact old enablement, disables new archives, committed state remains, torn journal retained PASS");
}
