#include "native_fabric_catalog.hpp"
#include <cassert>
#include <fstream>
#include <iterator>
#include <iostream>
int main(int argc,char** argv){
    using namespace mc;
    const std::string row=R"({"loader":{"version":"0.16.0","stable":true,"maven":"net.fabricmc:fabric-loader:0.16.0"},"intermediary":{"version":"1.21.1","maven":"net.fabricmc:intermediary:1.21.1"},"launcherMeta":{"ignored":"never executed"}})";
    std::vector<FabricLoaderVersion> out;
    assert(parse_fabric_loader_catalog("["+row+"]","1.21.1",out)&&out.size()==1&&out[0].stable);
    assert(!parse_fabric_loader_catalog("["+row+"]","1.21.2",out)&&out.size()==1);
    assert(!parse_fabric_loader_catalog("["+row+","+row+"]","1.21.1",out));
    auto bad=row;bad.replace(bad.find("net.fabricmc:fabric-loader"),25,"evil.remote:fabric-loader");
    assert(!parse_fabric_loader_catalog("["+bad+"]","1.21.1",out));
    assert(!parse_fabric_loader_catalog("[]","1.21.1",out));
    if(argc==2){std::ifstream in(argv[1]);std::string raw((std::istreambuf_iterator<char>(in)),{});assert(parse_fabric_loader_catalog(raw,"1.21.1",out));std::cout<<"actual official metadata loader entries="<<out.size()<<"\n";}
}
