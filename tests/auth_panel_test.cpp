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
    assert(auth_panel_touch(16,152)==AuthPanelAction::sign_in);
    assert(auth_panel_touch(16,168)==AuthPanelAction::cancel);
    assert(auth_panel_touch(16,184)==AuthPanelAction::sign_out);
    assert(auth_panel_touch(16,200)==AuthPanelAction::tls_probe);
    assert(auth_panel_touch(320,200)==AuthPanelAction::none);
    assert(auth_panel_touch(16,216)==AuthPanelAction::none);
    assert(!auth_wall_clock_plausible(0));
    assert(auth_wall_clock_plausible(1798560000LL));
    assert(auth_clock_consistent(1798560000LL,4007548800000ULL));
    assert(!auth_clock_consistent(1798560000LL,4007552400000ULL));
    assert(!auth_clock_consistent(1798560000LL,0));
    assert(auth_probe_if_clock_valid(nullptr,0).status==AuthMetadataStatus::clock_invalid);
    assert(auth_probe_if_clock_valid(nullptr,1798560000LL).status==AuthMetadataStatus::unavailable);
    std::puts("Auth panel: PASS (approval/consent gate, touch controls, clock preflight)");
}
