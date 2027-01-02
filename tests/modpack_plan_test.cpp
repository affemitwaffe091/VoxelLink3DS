#include "modpack_plan.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(int argc,char** argv){
    const std::string head=R"({"formatVersion":1,"game":"minecraft","dependencies":{"minecraft":"26.4.1"},"files":[)";
    const std::string row=R"({"path":"mods/a.jar","hashes":{"sha1":")"+std::string(40,'a')+R"(","sha512":")"+std::string(128,'b')+R"("},"fileSize":123,"downloads":["https://cdn.modrinth.com/data/abc/versions/def/a.jar"]})";
    PackPlan p;assert(parse_pack_plan(head+row+"]}",p)&&p.files.size()==1&&p.bytes==123);
    assert(!parse_pack_plan(head+row+","+row+"]}",p)&&p.bytes==123);
    auto unsafe=row;unsafe.replace(unsafe.find("mods/a.jar"),10,"../a.jar");assert(!parse_pack_plan(head+unsafe+"]}",p));
    auto external=row;external.replace(external.find("cdn.modrinth.com"),16,"example.com");assert(parse_pack_plan(head+external+"]}",p)&&p.unsupported==1&&p.files.empty());
    assert(parse_pack_plan(head+R"({"path":"mods/optional.jar","env":{"client":"optional"}},{"path":"mods/server.jar","env":{"client":"unsupported"}}]})",p)&&p.optional==1&&p.server_only==1);
    if(argc==2){assert(read_pack_plan(argv[1],p));std::printf("Real manifest: %zu required, %u bytes, %u unsupported\n",p.files.size(),p.bytes,p.unsupported);}
    puts("Modpack manifest planning, path and duplicate guards, required/optional/server filtering PASS");
}
