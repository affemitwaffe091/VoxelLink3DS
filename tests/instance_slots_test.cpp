#include "instance_slots.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
using namespace mc;
int main(int argc,char** argv){
    assert(argc==2);std::string base=argv[1];
    assert(instance_settings_path(0)=="sdmc:/voxellink-settings.vls");
    assert(instance_servers_path(0)=="sdmc:/voxellink-servers.vlp");
    for(unsigned i=1;i<instance_count;++i){
        assert(instance_servers_path(i)!=instance_servers_path(0));
        assert(instance_settings_path(i)!=instance_settings_path(0));
        for(unsigned j=0;j<i;++j){
            assert(instance_servers_path(i)!=instance_servers_path(j));
            assert(instance_settings_path(i)!=instance_settings_path(j));
        }
    }
    assert(instance_servers_path(instance_count).empty()&&instance_settings_path(instance_count).empty());
    unsigned slot=0;
    assert(!load_active_instance(base,slot)&&slot==0);
    assert(!save_active_instance(base,instance_count));
    assert(save_active_instance(base,2)&&load_active_instance(base,slot)&&slot==2);
    assert(save_active_instance(base,3)&&load_active_instance(base,slot)&&slot==3);
    {std::ofstream torn(base+".a",std::ios::trunc);torn<<"VLI1 3 ";}
    assert(!save_active_instance(base,0)&&load_active_instance(base,slot)&&slot==3);
    std::remove((base+".a").c_str());
    assert(save_active_instance(base,0)&&load_active_instance(base,slot)&&slot==0);
    std::remove((base+".a").c_str());std::remove((base+".b").c_str());
    const auto np=base+"-names";auto names=default_instance_names();bool missing=false;
    assert(!load_instance_names(np,names,missing)&&missing&&names[0]=="Default");
    names[3]="QA world";assert(save_instance_names(np,names));
    auto other=default_instance_names();assert(load_instance_names(np,other,missing)&&other==names&&!missing);
    names[3]="Creative";assert(save_instance_names(np,names));
    {std::ofstream torn(np+".a",std::ios::trunc);torn<<"VLN1 3\n";}
    assert(load_instance_names(np,other,missing)&&other==names);
    auto bad=names;bad[3]=" invalid";assert(!save_instance_names(np,bad));
    bad=names;bad[0]="New default";assert(!save_instance_names(np,bad));
    std::remove((np+".a").c_str());assert(save_instance_names(np,bad));
    assert(load_instance_names(np,other,missing)&&other==bad);
    std::remove((np+".a").c_str());std::remove((np+".b").c_str());
    puts("Instance paths, names and selection journals, bounds, torn-write recovery PASS");
}
