#include "launcher_versions.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace mc;
int main(int argc,char** argv){
    assert(argc==3);
    CatalogVersion known{"26.4.1","https://piston-meta.mojang.com/v1/packages/9e644161ef390571bf01f72f722d6a428aedbbfd/26.4.1.json","9e644161ef390571bf01f72f722d6a428aedbbfd","",VersionKind::release,779};
    VersionInstallation installed;
    assert(install_cached_version_metadata(argv[1],argv[2],known,"26.4.1",installed));
    assert(installed.protocol==779&&installed.wire_abi==779&&installed.source_version=="26.4.1");
    assert(load_version_installation(argv[2],known,installed));
    auto correct=known;known.sha1=std::string(40,'0');assert(!load_version_installation(argv[2],known,installed));
    assert(!remove_version_installation(argv[2],known,true));
    known=correct;assert(!remove_version_installation(argv[2],known,false));
    const auto sentinel=std::string(argv[2])+"/shared-native-assets";{std::ofstream f(sentinel);f<<"retain";}
    assert(remove_version_installation(argv[2],known,true)&&!load_version_installation(argv[2],known,installed)&&std::filesystem::exists(sentinel));
    assert(install_cached_version_metadata(argv[1],argv[2],known,"26.4.1",installed));
    std::cout<<"Exact version-specific metadata receipt and shared resource ABI passed\n";
}
