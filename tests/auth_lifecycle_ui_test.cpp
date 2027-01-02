#include "auth_worker.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace mc;
namespace {
constexpr char fixture_id[]="f1c71000-dead-beef-ffff-000000000001";
struct Fixture final:AuthTransport {
    unsigned starts=0,polls=0,discards=0,requests=0;
    uint64_t active=0,retired=0;
    bool approved_registration(std::string_view id)const override{return id==fixture_id;}
    AuthReply exchange(const AuthRequest& request)override{
        ++requests;assert(request.client_id==fixture_id&&!request.allow_refresh);
        AuthReply reply;reply.code=AuthReplyCode::ok;reply.security=AuthSecurity::verified_https;
        switch(request.step){
        case AuthStep::device_start:
            assert(!active&&request.generation>retired);active=request.generation;++starts;
            std::memcpy(reply.user_code.data(),"LOCAL-TEST",10);
            reply.expires_in_s=12;reply.interval_s=5;break;
        case AuthStep::device_poll:++polls;break;
        case AuthStep::minecraft_token:reply.expires_in_s=60;break;
        case AuthStep::ownership:reply.owns_java=true;break;
        case AuthStep::profile:
            std::memcpy(reply.profile.uuid.data(),"00000000000000000000000000000001",32);
            reply.profile.uuid[31]=char('0'+starts);
            std::memcpy(reply.profile.name.data(),"LocalFixture",12);reply.profile.name[12]=char('0'+starts);break;
        default:break;
        }
        assert(active==request.generation);return reply;
    }
    void discard(uint64_t generation)noexcept override{assert(active==generation);retired=generation;active=0;++discards;}
};
}
int main(){
    Fixture fixture;AuthWorker worker(fixture);AuthConfig config{};
    std::memcpy(config.client_id.data(),fixture_id,36);worker.configure(config,true,true);
    AuthPrivateScreen screen;
    // Explicit owner action only. Generic idle data cannot reveal anything.
    worker.service(100);assert(fixture.requests==0&&!worker.submit(AuthPanelAction::sign_in,false));
    assert(worker.submit(AuthPanelAction::sign_in,true));worker.service(100);
    auto current=worker.snapshot();assert(current.has_prompt&&!current.has_profile);
    assert(auth_private_visual(current.view(),100,false)==AuthPrivateVisual::hidden);
    screen.recorded(auth_private_visual(current.view(),100,true));assert(screen.exposed());
    assert(screen.needs_clear(current.view(),100,false,true));
    assert(screen.needs_clear(current.view(),100,true,false));
    assert(screen.needs_clear(current.view(),112,true,true)); // expires even if worker is blocked
    screen.cleared();assert(!screen.exposed());
    // Complete ordinary neutral full ownership/profile flow.
    for(unsigned i=0;i<6;++i)worker.service(105);
    current=worker.snapshot();assert(current.status==AuthStatus::ready&&!current.has_prompt&&current.has_profile);
    const auto first=fixture.active;assert(first!=0&&fixture.starts==1);
    screen.recorded(auth_private_visual(current.view(),105,true));
    assert(screen.exposed()&&auth_panel_may_close(current.view()));
    assert(worker.submit(AuthPanelAction::sign_out,true));
    current=worker.snapshot();assert(!current.has_profile&&!current.has_prompt);
    assert(screen.needs_clear(current.view(),106,true,true));screen.cleared();
    worker.service(106);assert(fixture.discards==1&&!fixture.active);
    // No implicit new login or refresh; switch only via fresh local sign in.
    worker.service(107);assert(fixture.starts==1);
    assert(worker.submit(AuthPanelAction::sign_in,true));worker.service(108);
    assert(fixture.active>first&&fixture.starts==2);
    for(unsigned i=0;i<6;++i)worker.service(113);
    current=worker.snapshot();assert(current.status==AuthStatus::ready&&current.has_profile);
    assert(current.profile.uuid[31]=='2'); // fixture only, never emitted
    screen.recorded(auth_private_visual(current.view(),113,true));
    worker.service(173);current=worker.snapshot();
    assert(current.status==AuthStatus::failed&&!current.has_profile&&!current.has_prompt&&fixture.discards==2);
    assert(screen.needs_clear(current.view(),173,true,true));
    assert(current.view().sign_in_enabled&&auth_panel_may_close(current.view()));
    worker.stop();worker.service(174);assert(worker.stopped());screen.cleared();
    std::puts("Auth lifecycle UI: neutral local consent, reveal/release/expiry, logout, switch, session-only retirement PASS");
}
