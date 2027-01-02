#include "resource_download.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
using namespace mc;
int main(int argc,char** argv){
    assert(argc==2);std::string path=argv[1];
    ResourceArtifact a{"test","","a9993e364706816aba3e25717850c26c9cd0d89d",3};
    assert(!verify_resource_file(path,a));
    {std::ofstream f(path,std::ios::binary);f<<"abc";}
    assert(verify_resource_file(path,a));
    ResourceArtifact strong=a;strong.sha512="ddaf35a193617abacc417349ae20413112e6fa4e89a97ea20a9eeee64b55d39a2192992a274fc1a836ba3c23a3feebbd454d4423643ce80e2a9ac94fa54ca49f";
    assert(verify_resource_file(path,strong));
    strong.sha512="ddaf35a193617abacc417349ae20413112e6fa4e89a97ea20a9eeee64b55d39a2192992a274fc1a836ba3c23a3feebbd454d4423643ce80e2a9ac94fa54ca490";
    assert(!verify_resource_file(path,strong));
    {std::ofstream f(path,std::ios::binary);f<<"abd";}
    assert(!verify_resource_file(path,a));
    {std::ofstream f(path,std::ios::binary);f<<"abcd";}
    assert(!verify_resource_file(path,a));
    std::remove(path.c_str());
    unsigned total=0;for(auto& x:official_resources)total+=x.size;for(auto& x:official_effects)total+=x.size;
    assert(total==resource_total_bytes);
    puts("Official artifact metadata and streaming SHA1/length verification PASS");
}
