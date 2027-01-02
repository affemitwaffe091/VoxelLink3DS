#include "launcher_store_job.hpp"
#include <cassert>
#include <iostream>
using namespace mc;
static LocalPackage package(const char* project,const char* version,bool enabled,bool valid=true){LocalPackage p;p.store_project=project;p.store_version=version;p.enabled=enabled;p.valid=valid;p.store_identity_verified=valid;return p;}
int main(){
    // Disabled downloaded archives do not participate in dependency conflicts.
    std::vector<LocalPackage> packages={package("FabricApi","v1",false),package("FabricApi","v2",true),package("Bad","v1",true,false),package("FabricApi","v3",false),package("Other","v1",true),package("bad/path","v2",true),package("Unverified","v1",true)};
    packages.back().store_identity_verified=false;
    auto active=active_store_identities(packages);assert(active.size()==2&&active[0].project=="FabricApi"&&active[0].version=="v2"&&active[1].project=="Other");
    packages[0].enabled=true;active=active_store_identities(packages);
    assert(active.size()==3&&active[0].project=="FabricApi"&&active[0].version=="v1"&&active[1].project=="FabricApi"&&active[1].version=="v2");
    std::cout<<"Disabled/invalid archives excluded, simultaneous active dependency versions preserved for conflict detection PASS\n";
}
