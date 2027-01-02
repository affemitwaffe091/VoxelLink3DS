#include "store_receipt.hpp"
#include "mod_library.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <sys/stat.h>
using namespace mc;
int main(int argc,char** argv){assert(argc==5);std::string root=argv[1],name="modrinth-Project-Version.jar";StoreFile f;f.project="Project";f.version="Version";f.filename="fixture.jar";f.url="https://cdn.modrinth.com/data/Project/versions/Version/fixture.jar";f.sha1=argv[2];f.sha512=argv[3];f.size=uint32_t(std::stoul(argv[4]));f.game="1.21.1";f.loader="fabric";f.dependencies={{"Dep","Pin","",StoreDependencyKind::required},{"","","local.jar",StoreDependencyKind::optional}};
    StoreVerifiedReceipt receipt;assert(!read_store_receipt(root,name,receipt)&&!verify_store_receipt(root,name,receipt));std::vector<LocalPackage> packages;assert(scan_packages(root,packages,false,true)&&packages.size()==1&&packages[0].valid&&!packages[0].store_identity_verified);
    // Simulate torn staging from interrupted previous acquisition; retain then repair.
    auto folder=root+"/.voxellink-store-receipts";mkdir(folder.c_str(),0700);
    auto staged=folder+"/"+name+".vsr.part";{std::ofstream torn(staged);torn<<"VSR1\npartial";}
    assert(record_store_receipt(root,f,StoreKind::mod)&&verify_store_receipt(root,name,receipt)&&receipt.project==f.project&&receipt.version==f.version&&receipt.dependencies_known&&receipt.dependencies.size()==2&&receipt.dependencies[0].version=="Pin"&&!receipt.dependencies[1].file.empty());
    {std::ifstream retained(staged+".retained-1");assert(retained&&retained.get()=='V');}
    auto dest=folder+"/"+name+".vsr";assert(std::rename(dest.c_str(),staged.c_str())==0&&!read_store_receipt(root,name,receipt));
    assert(record_store_receipt(root,f,StoreKind::mod)&&verify_store_receipt(root,name,receipt));
    assert(scan_packages(root,packages,false)&&packages[0].store_receipt_present&&!packages[0].store_identity_verified);assert(scan_packages(root,packages,false,true)&&packages[0].store_identity_verified);
    auto alternate=f;alternate.loader="forge";assert(record_store_receipt(root,alternate,StoreKind::mod)); // same bytes, prior immutable acquisition context
    // Retirement preserves cache identity only after exact restoration and hash check.
    std::string retired;assert(retire_package(root,name,retired)&&!verify_store_receipt(root,name,receipt));assert(restore_retired_package(root,retired,name)&&verify_store_receipt(root,name,receipt));
    // A legacy immutable VSR1 remains valid identity, but has no reverse metadata.
    {std::ofstream legacy(dest,std::ios::trunc);legacy<<"VSR1\n"<<f.project<<' '<<f.version<<' '<<f.game<<' '<<f.loader<<' '<<f.size<<' '<<f.sha1<<' '<<f.sha512<<' '<<name<<'\n';}
    assert(verify_store_receipt(root,name,receipt)&&!receipt.dependencies_known&&receipt.dependencies.empty());
    std::fstream bytes(root+"/"+name,std::ios::binary|std::ios::in|std::ios::out);bytes.seekp(15);bytes.put('X');bytes.close();assert(read_store_receipt(root,name,receipt)&&!verify_store_receipt(root,name,receipt)&&!record_store_receipt(root,f,StoreKind::mod));
    assert(!verify_store_receipt(root,"modrinth-Other-Version.jar",receipt));puts("Neutral archive: immutable receipt, exact SHA1/SHA512 verification, advisory scan, retirement/restore and changed bytes refusal PASS");}
