#include "native_fabric_catalog.hpp"
#include <cassert>
#include <fstream>
#include <iterator>
#include <iostream>
int main(int argc,char** argv){
    using namespace mc;
    std::vector<FabricApiVersion> out;
    assert(parse_fabric_api_catalog("[]","1.21.1",out)&&out.empty());
    assert(!parse_fabric_api_catalog(R"([{"project_id":"wrong"}])","1.21.1",out));
    if(argc==2){std::ifstream in(argv[1]);std::string raw((std::istreambuf_iterator<char>(in)),{});assert(parse_fabric_api_catalog(raw,"1.21.1",out)&&!out.empty());
       for(const auto& v:out)assert(v.file.project==fabric_api_project&&v.file.game=="1.21.1"&&v.file.loader=="fabric"&&v.file.sha1.size()==40&&v.file.sha512.size()==128);
       std::cout<<"actual official Fabric API metadata choices="<<out.size()<<"\n";
    }
}
