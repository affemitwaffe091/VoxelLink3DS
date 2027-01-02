#include "modpack_plan.hpp"
#include <cassert>
#include <fstream>
#include <iostream>
using namespace mc;
int main(int argc,char** argv){
    assert(argc==6);
    PackPlan p;
    assert(read_pack_plan(argv[1],p,"1.21.1",true));
    assert(p.game=="1.21.1"&&p.loader=="fabric-loader"&&p.loader_version=="0.16.0");
    assert(p.optional==1&&p.files.size()==1&&p.overrides.size()==2&&p.skipped_overrides==1);
    ResourceProgress progress;
    assert(stage_pack_overrides(p,argv[5],progress));
    std::ifstream config(std::string(argv[5])+"/config/test.json");
    std::string text;config>>text;assert(text=="{client}");
    std::ifstream forbidden(std::string(argv[5])+"/mods/blocked.jar");assert(!forbidden);
    assert(!stage_pack_overrides(p,argv[5],progress));
    assert(!read_pack_plan(argv[2],p,"1.21.1",false)); // traversal
    assert(!read_pack_plan(argv[3],p,"1.21.1",false)); // symlink
    assert(!read_pack_plan(argv[4],p,"1.21.1",false)); // case conflict
    std::cout<<"Bounded inert overrides, client precedence, optional inclusion and transactional guards PASS\n";
}
