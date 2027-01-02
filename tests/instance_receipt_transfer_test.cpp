#include "instance_registry.hpp"
#include "store_receipt.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace mc;
int main(int argc,char** argv){
    assert(argc==5);std::string root=argv[1],name="modrinth-Project-Version.jar";
    InstanceRegistry r(root+"/instances");assert(r.load(default_instance_names(),0)&&r.create(1,"Receipt source"));
    auto source=r.packages_path(1);std::filesystem::create_directories(source);
    std::filesystem::copy_file(root+"/"+name,source+"/"+name);
    StoreFile file;file.project="Project";file.version="Version";file.filename="fixture.jar";file.url="https://cdn.modrinth.com/data/Project/versions/Version/fixture.jar";
    file.sha1=argv[2];file.sha512=argv[3];file.size=uint32_t(std::stoul(argv[4]));file.game="26.4.1";file.loader="fabric";file.loaders={"fabric"};
    file.dependencies.push_back({"Dependency","Pinned","",StoreDependencyKind::required});
    assert(record_store_receipt(source,file,StoreKind::mod));
    {std::ofstream f(source+"/.voxellink-store-receipts/unknown.part");f<<"retain source only";}
    {std::ofstream f(source+"/.voxellink-store-activation.pending.part.retained-1");f<<"retained interrupted preparation";}
    assert(r.duplicate(1,2,"Duplicate"));StoreVerifiedReceipt receipt;
    assert(verify_store_receipt(r.packages_path(2),name,receipt)&&receipt.sha512==file.sha512&&receipt.dependencies_known&&receipt.dependencies.size()==1&&receipt.dependencies[0].version=="Pinned");
    assert(!std::filesystem::exists(r.packages_path(2)+"/.voxellink-store-receipts/unknown.part"));
    assert(!std::filesystem::exists(r.packages_path(2)+"/.voxellink-store-activation.pending.part.retained-1"));
    std::string key;assert(r.export_instance(1,root+"/exports",key)&&r.import_instance(3,root+"/exports",key,"Imported",true));
    assert(verify_store_receipt(r.packages_path(3),name,receipt)&&std::filesystem::exists(source+"/.voxellink-store-receipts/unknown.part"));
    std::cout<<"Verified acquisition receipt survives exact local duplicate/export/import; unrelated stage not copied PASS\n";
}
