#include "launcher_recovery.hpp"
#include <cassert>
#include <fstream>
#include <filesystem>
#include <iostream>
int main(int argc,char** argv){
    assert(argc==2);using namespace mc;const std::string root=argv[1],path=root+"/recovery";
    {LauncherRecovery r(path);assert(r.begin(77)==PreviousSession::fresh);}
    {LauncherRecovery r(path);assert(r.begin(77)==PreviousSession::interrupted);assert(r.finish());}
    {LauncherRecovery r(path);assert(r.begin(77)==PreviousSession::clean);assert(r.finish());}
    auto logs=root+"/events";
    for(unsigned i=0;i<1200;++i)assert(append_maintenance_event(logs,MaintenanceEvent::version_refresh,i));
    auto lines=maintenance_log(logs,5);assert(lines.size()==5&&lines.back()=="Official version catalog updated (1199)");
    {std::ofstream f(logs,std::ios::app);f<<"Bearer private-data should never be displayed\n";}
    lines=maintenance_log(logs,5);assert(lines.back()=="Official version catalog updated (1199)");
    assert(std::filesystem::file_size(logs)<8300);
    assert(append_maintenance_event(logs,MaintenanceEvent::online_admitted,779));
    assert(append_maintenance_event(logs,MaintenanceEvent::package_update_not_applied));
    lines=maintenance_log(logs,2);assert(lines.size()==2&&lines[0]=="Ordinary authenticated multiplayer admitted (protocol) (779)"&&lines[1]=="Package update not activated");
    assert(!append_maintenance_event(logs,MaintenanceEvent(255)));
    std::cout<<"Durable interrupted-session detection, clean recovery and bounded typed maintenance log passed\n";
}
