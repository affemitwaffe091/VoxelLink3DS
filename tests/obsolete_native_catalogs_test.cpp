#include "obsolete_native_catalogs.hpp"
#include "native_version_assets.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
int main(int argc,char** argv){assert(argc==3);std::string current=argv[1],older=argv[2];auto root=mc::native_version_asset_root(current,779);assert(std::filesystem::is_directory(root));
    const auto old_dir=std::filesystem::path(older).filename().string();assert(old_dir.rfind("native-assets-779-v",0)==0);
    auto dest=current+"/"+old_dir;std::filesystem::copy(older,dest,std::filesystem::copy_options::recursive);
    auto candidates=mc::inspect_obsolete_native_catalogs(current);assert(candidates.count==1&&candidates.bytes>1000000);
    mc::ObsoleteNativeCatalogs removed;assert(!mc::clear_obsolete_native_catalogs(current,false,removed)&&std::filesystem::exists(dest));
    {std::ofstream extra(dest+"/unrecognized-file");extra<<"keep";}
    assert(mc::inspect_obsolete_native_catalogs(current).count==0);
    assert(mc::clear_obsolete_native_catalogs(current,true,removed)&&removed.count==0&&std::filesystem::exists(dest+"/unrecognized-file"));
    std::filesystem::remove(dest+"/unrecognized-file");
    {std::ofstream extra(current+"/original-client.jar");extra<<"private source fixture";}
    assert(mc::clear_obsolete_native_catalogs(current,true,removed)&&removed.count==1&&removed.bytes==candidates.bytes);
    assert(!std::filesystem::exists(dest)&&std::filesystem::exists(root)&&std::filesystem::exists(current+"/original-client.jar"));
    std::cout<<"Verified current receipt, exact historical generated file set and SHA256, explicit cleanup; unknown files and source preserved\n";
}
