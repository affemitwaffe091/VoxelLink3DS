#include "launcher_install.hpp"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
int main(int argc,char** argv){
    assert(argc==3);using namespace mc;std::string cache=argv[1],root=argv[2];
    for(const auto& a:official_resources){std::ofstream f(cache+"/"+a.name);f<<"test";}
    {std::ofstream f(cache+"/my-private-file");f<<"untouched";}
    auto selected=select_runtime_assets(root,cache+"/legacy-not-present");
    assert(selected.managed&&selected.latest&&!selected.root.empty()&&runtime_visual_catalog(selected.root)==selected.root+"/full-vanilla-native.vft");
    assert(select_runtime_assets(root+"/missing",cache+"/legacy-not-present").root.empty());
    assert(native_source_cache_bytes(cache)==12);
    assert(!cleanup_native_source_cache(cache,root,false));
    assert(!cleanup_native_source_cache(cache,root+"/not-a-version",true));
    assert(native_source_cache_bytes(cache)==12);
    assert(cleanup_native_source_cache(cache,root,true));
    assert(native_source_cache_bytes(cache)==0&&std::filesystem::exists(cache+"/my-private-file"));
    std::cout<<"Explicit source cache cleanup retains verified generated data and unrelated files\n";
}
