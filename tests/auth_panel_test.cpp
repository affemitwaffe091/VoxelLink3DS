#include "auth_panel.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace mc;
int main() {
    UnavailableAuthTransport transport;
    AuthFlow flow(transport);
    AuthPanel panel(flow);
    AuthConfig config{};
    std::memcpy(config.client_id.data(),"f1c71000-dead-beef-ffff-000000000001",36);
    panel.configure(config,true,false); // Review pending; do not contact account services.
    assert(!panel.view().sign_in_enabled);
    panel.activate(AuthPanelAction::sign_in,1,true);
    assert(panel.view().notice==AuthPanelNotice::review_pending);
    panel.configure(config,true,true);
    assert(panel.view().sign_in_enabled);
    panel.activate(AuthPanelAction::sign_in,2,false);
    assert(flow.status()==AuthStatus::cancelled);
    panel.activate(AuthPanelAction::sign_in,3,true);
    assert(flow.error()==AuthError::provider_required);
    panel.activate(AuthPanelAction::tls_probe,4,false);
    assert(!panel.take_tls_probe_request());
    panel.activate(AuthPanelAction::tls_probe,5,true);
    assert(panel.take_tls_probe_request() && !panel.take_tls_probe_request());
    panel.activate(AuthPanelAction::sign_out,6,true);
    assert(!panel.view().profile && flow.status()==AuthStatus::cancelled);
    config.goal=AuthGoal::microsoft_identity_only;
    panel.configure(config,true,false);
    assert(panel.view().sign_in_enabled);
    panel.activate(AuthPanelAction::sign_in,7,true);
    assert(flow.error()==AuthError::provider_required);
    AuthPanelView pending;pending.status=AuthStatus::waiting_for_browser;
    AuthPrompt prompt;prompt.deadline_s=120;pending.prompt=&prompt;pending.cancel_enabled=true;
    assert(!auth_panel_may_close(pending)&&auth_prompt_remaining(pending,100)==20);
    assert(auth_prompt_remaining(pending,120)==0&&auth_prompt_remaining(pending,0)==0);
    pending.status=AuthStatus::ready;pending.cancel_enabled=false;
    assert(auth_panel_may_close(pending)&&auth_prompt_remaining(pending,100)==0);
    pending.status=AuthStatus::verifying_ownership;assert(!auth_panel_may_close(pending));
    pending.status=AuthStatus::failed;assert(auth_panel_may_close(pending));
    assert(std::strcmp(auth_panel_stage(AuthStatus::ready),"Minecraft profile verified")==0);
    assert(std::strcmp(auth_panel_stage(AuthStatus::identity_verified),"Microsoft identity verified only")==0);
    assert(auth_panel_touch(16,177)==AuthPanelAction::sign_in);
    assert(auth_panel_touch(164,177)==AuthPanelAction::cancel);
    assert(auth_panel_touch(16,202)==AuthPanelAction::sign_out);
    assert(auth_panel_touch(164,202)==AuthPanelAction::tls_probe);
    assert(auth_panel_touch(320,200)==AuthPanelAction::none);
    assert(auth_panel_touch(160,202)==AuthPanelAction::none);
    assert(auth_panel_touch(155,199)==AuthPanelAction::sign_in);
    assert(auth_panel_touch(156,199)==AuthPanelAction::none);
    assert(auth_panel_touch(311,224)==AuthPanelAction::tls_probe);
    assert(auth_panel_touch(312,224)==AuthPanelAction::none);
    assert(auth_panel_touch(164,201)==AuthPanelAction::none);
    assert(auth_panel_touch(164,225)==AuthPanelAction::none);
    AuthPanelView time_panel;AuthLocalClockView time_view;time_view.consistent=true;
    assert(auth_panel_clock_touch(time_panel,time_view,18,118)==-60&&auth_panel_clock_touch(time_panel,time_view,91,120)==-15&&auth_panel_clock_touch(time_panel,time_view,163,120)==15&&auth_panel_clock_touch(time_panel,time_view,301,134)==60);
    assert(!auth_panel_clock_touch(time_panel,time_view,86,118)&&!auth_panel_clock_touch(time_panel,time_view,164,202));
    time_panel.status=AuthStatus::failed;assert(auth_panel_clock_touch(time_panel,time_view,234,151)==60&&!auth_panel_clock_touch(time_panel,time_view,234,118));
    time_panel.status=AuthStatus::waiting_for_browser;assert(!auth_panel_clock_touch(time_panel,time_view,234,151));time_panel.status=AuthStatus::ready;assert(!auth_panel_clock_touch(time_panel,time_view,234,118));
    time_panel.status=AuthStatus::idle;time_panel.cancel_enabled=true;assert(!auth_panel_clock_touch(time_panel,time_view,18,118));time_panel.cancel_enabled=false;time_view.consistent=false;assert(!auth_panel_clock_touch(time_panel,time_view,18,118));
    assert(!auth_wall_clock_plausible(0));
    assert(auth_wall_clock_plausible(1798560000LL));
    assert(auth_clock_consistent(1798560000LL,4007548800000ULL));
    assert(!auth_clock_consistent(1798560000LL,4007552400000ULL));
    assert(!auth_clock_consistent(1798560000LL,0));
    AuthLocalClock gate;
    assert(!gate.confirm(1798560000LL,4007548800000ULL,100,false));
    assert(!gate.view(1798560000LL,4007548800000ULL,100).confirmed);
    assert(gate.confirm(1798560000LL,4007548800000ULL,100,true));
    assert(gate.view(1798560010LL,4007548810000ULL,110).confirmed);
    assert(!gate.view(1798560050LL,4007548850000ULL,110).confirmed);
    assert(!gate.view(1798560000LL,4007548800000ULL,99).confirmed);
    assert(!gate.view(1798560010LL,4007548800000ULL,110).confirmed);
    gate.clear();assert(!gate.view(1798560010LL,4007548810000ULL,110).confirmed);
    assert(!gate.set_offset_minutes(60,false));assert(!gate.set_offset_minutes(11,true));assert(!gate.set_offset_minutes(15*60,true));
    assert(gate.set_offset_minutes(60,true));auto local=gate.view(1798563600LL,4007552400000ULL,200);
    assert(local.raw_local_seconds==1798563600LL&&local.unix_seconds==1798560000LL&&local.offset_minutes==60&&local.consistent&&!local.confirmed);
    assert(gate.confirm(1798563600LL,4007552400000ULL,200,true));
    assert(gate.view(1798563610LL,4007552410000ULL,210).confirmed);
    assert(!gate.view(1798563630LL,4007552430000ULL,210).confirmed);
    assert(gate.set_offset_minutes(-210,true));assert(!gate.view(1798563610LL,4007552410000ULL,210).confirmed);
    assert(gate.view(1798563600LL,4007552400000ULL,200).unix_seconds==1798576200LL);
    assert(!gate.confirm(INT64_MAX,UINT64_MAX,200,true));

    assert(auth_probe_if_clock_valid(nullptr,0).status==AuthMetadataStatus::clock_invalid);
    assert(auth_probe_if_clock_valid(nullptr,1798560000LL).status==AuthMetadataStatus::unavailable);
    std::puts("Auth panel: PASS (approval/consent gate, touch controls, clock preflight)");
}
