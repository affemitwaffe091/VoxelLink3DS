#include "launcher_store_job.hpp"
#include "store_receipt.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace mc;
int main(int argc,char** argv){
    assert(argc==5);std::string root=argv[1],name="modrinth-Project-Version.jar";
    StoreFile file;file.project="Project";file.version="Version";file.filename="fixture.jar";
    file.url="https://cdn.modrinth.com/data/Project/versions/Version/fixture.jar";
    file.sha1=argv[2];file.sha512=argv[3];file.size=uint32_t(std::stoul(argv[4]));file.game="26.4.1";file.loader="fabric";file.loaders={"fabric"};
    StoreInstallPlan plan;plan.required={file};plan.bytes=file.size;
    std::vector<StoreInstalledIdentity> installed;std::string why;
    assert(!verify_relevant_active_store_identities(root,plan,installed,why)&&!why.empty()); // filename advisory only
    assert(record_store_receipt(root,file,StoreKind::mod));
    assert(verify_relevant_active_store_identities(root,plan,installed,why)&&installed.size()==1&&installed[0].version=="Version");
    auto second=file;second.version="Older";second.url="https://cdn.modrinth.com/data/Project/versions/Older/fixture.jar";
    const auto second_name=store_destination_name(second,StoreKind::mod);assert(!second_name.empty());
    std::filesystem::copy_file(root+"/"+name,root+"/"+second_name);
    assert(record_store_receipt(root,second,StoreKind::mod));
    assert(verify_relevant_active_store_identities(root,plan,installed,why)&&installed.size()==2&&!validate_store_plan(plan,installed));
    LocalPackage old;old.filename=name;
    assert(disable_uncommitted_store_archives(root,{old},{name,second_name}));
    bool old_enabled=false,new_enabled=true;
    assert(local_package_enabled(root,name,old_enabled)&&old_enabled&&local_package_enabled(root,second_name,new_enabled)&&!new_enabled);
    assert(verify_relevant_active_store_identities(root,plan,installed,why)&&installed.size()==1&&validate_store_plan(plan,installed));
    {std::fstream corrupt(root+"/"+second_name,std::ios::in|std::ios::out|std::ios::binary);corrupt.seekp(15);corrupt.put('X');}
    assert(verify_relevant_active_store_identities(root,plan,installed,why)&&installed.size()==1);
    // Disabled versions with stale metadata must not exhaust the active
    // dependency verification budget. No enormous files are created; fake
    // receipt size is intentionally inconsistent with the tiny local archive.
    for(unsigned i=0;i<8;++i){
        auto stale=file;stale.version="Stale"+std::to_string(i);stale.url="https://cdn.modrinth.com/data/Project/versions/"+stale.version+"/fixture.jar";
        auto stale_name=store_destination_name(stale,StoreKind::mod);assert(!stale_name.empty());
        std::filesystem::copy_file(root+"/"+name,root+"/"+stale_name);
        assert(set_package_enabled(root,stale_name,false));
        std::ofstream receipt(root+"/.voxellink-store-receipts/"+stale_name+".vsr");
        receipt<<"VSR1\n"<<stale.project<<' '<<stale.version<<' '<<stale.game<<" fabric "<<store_file_cap<<' '<<stale.sha1<<' '<<stale.sha512<<' '<<stale_name<<"\n";
    }
    assert(verify_relevant_active_store_identities(root,plan,installed,why)&&installed.size()==1);
    assert(set_package_enabled(root,second_name,true));
    assert(!verify_relevant_active_store_identities(root,plan,installed,why)&&why.find("Unverified")!=why.npos);
    std::cout<<"Verified relevant archive hashes, disabled corrupt archive excluded, multiple active versions conflict, advisory/changed bytes fail closed PASS\n";
}
