#include "server_model_owner_session.hpp"
#include <cassert>
int main(){
    using namespace mc;
    NativeLayeredInstall prior;prior.visual_root=prior.base_asset_root="root";prior.generation=17;prior.vft_sha256=std::string(64,'a');
    ServerModelOwnerSession owner;
    assert(!owner.begin(7,prior,true,{},false,true,true));assert(owner.begin(7,prior,true,{},true,true,true));
    PackState pack;pack.ticket.session_generation=7;pack.offer.session_generation=7;pack.ticket.revision=1;pack.offer.sha1=std::string(40,'b');pack.stage=PackStage::verified_local;
    std::vector<LauncherServerModelInput> next;assert(owner.propose(pack,std::string(64,'c'),{pack},next)&&next.size()==1);
    assert(!owner.commit_after_ack(next,{pack}));pack.stage=PackStage::applied;
    assert(owner.commit_after_ack(next,{pack})&&owner.current({pack},7)&&!owner.current({},7)&&!owner.current({pack},8));
    auto second=pack;second.ticket.revision=2;second.ticket.id[0]=second.offer.id[0]=1;second.offer.sha1=std::string(40,'d');second.stage=PackStage::verified_local;
    assert(!owner.propose(second,std::string(64,'c'),{pack,second},next));assert(owner.propose(second,std::string(64,'e'),{pack,second},next));
    assert(!owner.propose(second,std::string(64,'e'),{second},next));owner.clear();assert(!owner.initialized());
    LauncherServerModelJob online;online.instance=1;online.session_generation=7;online.package_root="packages";online.version_root="version";online.projection_parent="derived";online.server_cache_root="cache";online.jar="client.jar";online.policy={true,true,false,false,0};
    second.offer.url="https://example.invalid/private-query";online.server={{second,std::string(64,'e')}};online.result=NativeServerModelStatus::cache_miss;
    ServerModelOfflineReview review;assert(review.capture(online,12,"127.0.0.1:25581")&&review.matches(1,12,"packages",{}));
    assert(!review.matches(1,13,"packages",{})&&!review.matches(1,12,"other",{}));
    LauncherServerModelJob offline;assert(review.prepare_job(offline)&&offline.policy.explicit_offline_prepare&&offline.policy.allow_uncached&&!offline.policy.configuration_phase&&offline.server[0].state.offer.url.empty());
}
