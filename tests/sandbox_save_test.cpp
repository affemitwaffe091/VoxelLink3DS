#include "sandbox_save.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
using namespace mc;
int main(int argc,char** argv){
    assert(argc==2);std::string path=argv[1];
    World world;SandboxPose pose;
    assert(load_sandbox(path,world,pose)==SandboxLoad::missing);
    std::vector<BlockState> states(SECTION_VOLUME,2);
    for(int x=-1;x<=1;++x)for(int z=-1;z<=1;++z)for(int y=0;y<2;++y)assert(world.put_section({x,y,z},states.data()));
    pose={{-4.25,8.5,12.75},90,-20,7};
    assert(world.set_block(-4,5,12,3)&&save_sandbox(path,world,pose));
    World restored;SandboxPose loaded;
    assert(load_sandbox(path,restored,loaded)==SandboxLoad::valid&&restored.block(-4,5,12)==3&&loaded.pos.x==-4.25&&loaded.slot==7);
    assert(save_sandbox(path,world,pose)); // identical payload, no new journal generation
    {std::ifstream f(path+".b");assert(!f);}
    assert(world.set_block(-4,5,12,0)&&save_sandbox(path,world,pose));
    assert(load_sandbox(path,restored,loaded)==SandboxLoad::valid&&restored.block(-4,5,12)==0);
    {std::ofstream f(path+".b",std::ios::binary|std::ios::trunc);f<<"torn";}
    assert(load_sandbox(path,restored,loaded)==SandboxLoad::valid&&restored.block(-4,5,12)==3);
    assert(!save_sandbox(path,world,pose)); // preserve unrecognized slot
    assert(world.set_block(-4,5,12,999)&&!save_sandbox(path,world,pose));
    std::remove((path+".a").c_str());std::remove((path+".b").c_str());
    assert(sandbox_path(0)!=sandbox_path(1)&&sandbox_path(4).empty());
    puts("Sandbox world/pose persistence, idempotent journal, torn-slot recovery, nonlocal state rejection PASS");
}
