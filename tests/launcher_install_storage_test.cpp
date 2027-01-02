#include "launcher_install.hpp"
#include "launcher_storage.hpp"
#include <cassert>
#include <fstream>
#include <cstdio>
using namespace mc;
int main(int argc,char** argv){
    assert(argc==2);const std::string root=argv[1];
    const ResourceArtifact files[]={{"source.bin","https://example.invalid/source.bin","a9993e364706816aba3e25717850c26c9cd0d89d",3}};
    const auto reserve=native_catalog_storage_reserve;
    assert(native_install_required_bytes(root,files,1,true)==reserve+3);
    {std::ofstream f(root+"/source.bin.part");f<<"a";}
    assert(native_install_required_bytes(root,files,1,true)==reserve+2);
    {std::ofstream f(root+"/source.bin");f<<"abc";}
    assert(native_install_required_bytes(root,files,1,true)==reserve);
    assert(native_install_required_bytes(root,files,1,false)==512u*1024u);
    {std::ofstream f(root+"/source.bin");f<<"xyz";}
    assert(native_install_required_bytes(root,files,1,true)==reserve+2);
    {std::ofstream f(root+"/source.bin.part");f<<"abcd";}
    assert(native_install_required_bytes(root,files,1,true)==reserve+3);
    assert(native_install_required_bytes(root,nullptr,9999,true)==UINT64_MAX);
    puts("PASS native source storage, verified raw cache and bounded partial estimates");
}
