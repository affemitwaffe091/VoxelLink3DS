#include "launcher_mod_inspection.hpp"
#include "mod_library.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(int argc,char** argv){
    assert(argc==2);LauncherModInspectionJob j;j.root=argv[1];j.filename="fixture.jar";
    j.done=false;j.run();assert(j.done&&j.progress.state==ResourceState::complete&&j.report.bindable_variants==2);
    assert(set_package_enabled(j.root,j.filename,false));j.done=false;j.run();
    assert(j.done&&j.progress.state==ResourceState::failed&&!j.report.bindable_variants);
    assert(set_package_enabled(j.root,j.filename,true));j.progress.cancel=true;j.done=false;j.run();
    assert(j.done&&j.progress.state==ResourceState::cancelled&&!j.report.bindable_variants);
    j.progress.cancel=false;j.filename="../fixture.jar";j.run();assert(j.progress.state==ResourceState::failed);
    j.filename="bad.jar";j.run();assert(j.progress.state==ResourceState::failed);
    puts("Explicit local bounded data inspection, disabled/traversal/refusal/cancellation PASS");
}
