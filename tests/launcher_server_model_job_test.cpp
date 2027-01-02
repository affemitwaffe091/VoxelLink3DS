#include "launcher_server_model_job.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
int main(){LauncherServerModelJob j;
    j.instance=1;j.session_generation=7;j.package_root="neutral/packages";j.version_root="neutral/version";j.projection_parent="neutral/packages/derived-visuals";j.server_cache_root="neutral/cache";j.jar="neutral/client.jar";j.policy.configuration_phase=true;j.policy.no_authoritative_world=true;
    assert(j.capture_valid());j.local_names={"a.zip"};assert(!j.capture_valid());j.expected_local_stack=std::string(64,'a');assert(j.capture_valid());
    LauncherServerModelInput p;p.state.ticket.session_generation=p.state.offer.session_generation=7;p.state.ticket.revision=1;p.state.ticket.id[0]=p.state.offer.id[0]=1;p.state.offer.sha1=std::string(40,'b');p.verified_sha256=std::string(64,'c');p.state.stage=PackStage::verified_local;j.server.push_back(p);assert(j.capture_valid());
    std::vector<LauncherServerModelInput> current;
    auto applied=p.state;applied.stage=PackStage::applied;
    auto offered=p.state;offered.ticket.revision=2;offered.ticket.id[0]=offered.offer.id[0]=2;offered.stage=PackStage::offered;
    assert(current_server_model_layers({p},{applied,offered},7,current)&&current.size()==1&&current[0].state.stage==PackStage::applied);
    auto unexpected=offered;unexpected.stage=PackStage::applied;
    assert(!current_server_model_layers({p},{applied,unexpected},7,current)&&current.size()==1);
    assert(!current_server_model_layers({p},{offered},7,current));
    auto stale=applied;stale.ticket.revision=4;assert(!current_server_model_layers({p},{stale},7,current));
    j.server[0].state.stage=PackStage::accepted;assert(!j.capture_valid());j.server[0].state.stage=PackStage::applied;assert(j.capture_valid());
    j.server.push_back(p);assert(!j.capture_valid());j.server.pop_back();j.server[0].state.ticket.session_generation=8;assert(!j.capture_valid());j.server[0].state.ticket.session_generation=7;assert(j.capture_valid());
    j.local_names={"../escape.zip"};assert(!j.capture_valid());j.local_names={"a.zip"};j.policy.no_authoritative_world=false;assert(!j.capture_valid());j.policy.no_authoritative_world=true;
    j.prepared=std::make_unique<PreparedVisualMaterials>();j.result=NativeServerModelStatus::ready_for_owner;j.candidate.owner_ready=true;j.candidate.session_generation=7;
    assert(j.matches_selection(1,7,"neutral/packages",{"a.zip"},std::string(64,'a'),true,true));assert(!j.matches_selection(2,7,"neutral/packages",{"a.zip"},std::string(64,'a'),true,true));assert(!j.matches_selection(1,8,"neutral/packages",{"a.zip"},std::string(64,'a'),true,true));assert(!j.matches_selection(1,7,"neutral/packages",{"other.zip"},std::string(64,'a'),true,true));assert(!j.matches_selection(1,7,"neutral/packages",{"a.zip"},std::string(64,'a'),false,true));assert(!j.matches_selection(1,7,"neutral/packages",{"a.zip"},std::string(64,'a'),true,false));j.progress.cancel=true;assert(!j.matches_selection(1,7,"neutral/packages",{"a.zip"},std::string(64,'a'),true,true));
    puts("PASS exact server-model job capture and owner selection/session/phase/stage gates");
}
