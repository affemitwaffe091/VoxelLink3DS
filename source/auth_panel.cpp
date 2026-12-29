#include "auth_panel.hpp"
namespace mc {
void AuthPanel::configure(const AuthConfig& config, bool verified, bool approved) {
    flow_.cancel();
    config_ = config;
    registered_ = verified;
    approved_ = approved;
    notice_ = !registered_ ? AuthPanelNotice::registration_required :
        (!approved_ && config_.goal==AuthGoal::gameplay) ? AuthPanelNotice::review_pending : AuthPanelNotice::none;
    probe_ = false;
}
void AuthPanel::activate(AuthPanelAction action, uint64_t now, bool local) {
    if (!local) return;
    if (action == AuthPanelAction::sign_in) {
        const auto v = view();
        if (!registered_) notice_ = AuthPanelNotice::registration_required;
        else if (!approved_ && config_.goal==AuthGoal::gameplay) notice_ = AuthPanelNotice::review_pending;
        else if (v.sign_in_enabled)
            notice_ = flow_.begin(config_, now, true) ? AuthPanelNotice::none :
                AuthPanelNotice::provider_required;
    } else if (action == AuthPanelAction::cancel || action == AuthPanelAction::sign_out) {
        flow_.cancel();
        probe_ = false;
        notice_ = AuthPanelNotice::none;
    } else if (action == AuthPanelAction::tls_probe) {
        probe_ = true;
        notice_ = AuthPanelNotice::tls_probe_requested;
    }
}
void AuthPanel::tick(uint64_t now) { flow_.tick(now); }
AuthPanelView AuthPanel::view() const noexcept {
    AuthPanelView v;
    v.status = flow_.status(); v.notice = notice_; v.goal = config_.goal;
    const bool terminal = v.status == AuthStatus::idle || v.status == AuthStatus::failed ||
        v.status == AuthStatus::cancelled || v.status == AuthStatus::identity_verified;
    v.sign_in_enabled = registered_ && (approved_ || config_.goal==AuthGoal::microsoft_identity_only) && terminal;
    v.cancel_enabled = !terminal && v.status != AuthStatus::ready;
    v.sign_out_enabled = v.status == AuthStatus::ready;
    v.error = auth_error_text(flow_.error());
    v.prompt = flow_.prompt();
    v.profile = flow_.profile();
    return v;
}
bool AuthPanel::take_tls_probe_request() noexcept {
    const bool result = probe_;
    probe_ = false;
    return result;
}
AuthPanelAction auth_panel_touch(uint16_t x, uint16_t y) noexcept {
    if (x >= 320 || y >= 240) return AuthPanelAction::none;
    // Bottom console (8x8 cells): four buttons at rows 19, 21, 23, 25.
    if (x >= 16 && x < 304) {
        if (y >= 152 && y < 168) return AuthPanelAction::sign_in;
        if (y >= 168 && y < 184) return AuthPanelAction::cancel;
        if (y >= 184 && y < 200) return AuthPanelAction::sign_out;
        if (y >= 200 && y < 216) return AuthPanelAction::tls_probe;
    }
    return AuthPanelAction::none;
}
bool auth_wall_clock_plausible(int64_t seconds) noexcept {
    // Broad sanity range only. Real trust comes from verified CA and hostname;
    // a wrong but plausible wall clock can still reject/accept certificates.
    return seconds >= 1704067200LL && seconds < 4102444800LL; // 2024 through 2099.
}
bool auth_clock_consistent(int64_t seconds,uint64_t milliseconds_since_1900) noexcept {
    constexpr uint64_t epoch_delta=2208988800ULL;
    if(!auth_wall_clock_plausible(seconds)||milliseconds_since_1900/1000<epoch_delta)return false;
    const uint64_t derived=milliseconds_since_1900/1000-epoch_delta;
    const auto wall=static_cast<uint64_t>(seconds);
    return (derived>=wall?derived-wall:wall-derived)<=2;
}
AuthMetadataResult auth_probe_if_clock_valid(const char* ca, int64_t seconds) noexcept {
    if (!auth_wall_clock_plausible(seconds)) return {AuthMetadataStatus::clock_invalid};
    return probe_public_identity_metadata(ca);
}
}
