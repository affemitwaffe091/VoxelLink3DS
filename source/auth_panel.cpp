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
const char* auth_panel_stage(AuthStatus status) noexcept {
    switch(status){
        case AuthStatus::idle:return "Not signed in";
        case AuthStatus::starting:return "Requesting device authorization";
        case AuthStatus::waiting_for_browser:return "Waiting for your browser";
        case AuthStatus::exchanging_xbox:return "Verifying Xbox account";
        case AuthStatus::exchanging_service:return "Opening Minecraft session";
        case AuthStatus::verifying_ownership:return "Checking Minecraft ownership";
        case AuthStatus::loading_profile:return "Loading Minecraft profile";
        case AuthStatus::ready:return "Minecraft profile verified";
        case AuthStatus::refreshing:return "Renewing authorization";
        case AuthStatus::failed:return "Sign-in failed";
        case AuthStatus::cancelled:return "Sign-in cancelled / signed out";
        case AuthStatus::identity_verified:return "Microsoft identity verified only";
    }
    return "Sign-in state unavailable";
}
bool auth_panel_may_close(const AuthPanelView& v) noexcept {
    // A pending operation must first be explicitly cancelled. Leaving a ready
    // panel preserves its memory-only session, not a credential file.
    if(v.cancel_enabled)return false;
    return v.status==AuthStatus::idle||v.status==AuthStatus::ready||
           v.status==AuthStatus::failed||v.status==AuthStatus::cancelled||
           v.status==AuthStatus::identity_verified;
}
uint64_t auth_prompt_remaining(const AuthPanelView& v,uint64_t now) noexcept {
    if(v.status!=AuthStatus::waiting_for_browser||!v.prompt||!now||now>=v.prompt->deadline_s)return 0;
    return v.prompt->deadline_s-now;
}
AuthPrivateVisual auth_private_visual(const AuthPanelView& v,uint64_t now,bool reveal) noexcept {
    if(!reveal)return AuthPrivateVisual::hidden;
    if(v.status==AuthStatus::waiting_for_browser&&auth_prompt_remaining(v,now))return AuthPrivateVisual::device_code;
    if(v.status==AuthStatus::ready&&v.profile)return AuthPrivateVisual::profile_name;
    return AuthPrivateVisual::hidden;
}
AuthPanelAction auth_panel_touch(uint16_t x, uint16_t y) noexcept {
    if (x >= 320 || y >= 240) return AuthPanelAction::none;
    if(y>=177&&y<200){
        if(x>=8&&x<156)return AuthPanelAction::sign_in;
        if(x>=164&&x<312)return AuthPanelAction::cancel;
    }
    if(y>=202&&y<225){
        if(x>=8&&x<156)return AuthPanelAction::sign_out;
        if(x>=164&&x<312)return AuthPanelAction::tls_probe;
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
bool AuthLocalClock::set_offset_minutes(int minutes,bool local) noexcept {
    if(!local||minutes < -14*60||minutes > 14*60||minutes%15)return false;
    if(offset_minutes_!=minutes){offset_minutes_=minutes;clear();}return true;
}
bool AuthLocalClock::confirm(int64_t wall,uint64_t ms,uint64_t mono,bool local) noexcept {
    if(!local)return false;
    clear();if(!auth_clock_consistent(wall,ms)||!mono||!auth_wall_clock_plausible(wall-int64_t(offset_minutes_)*60))return false;
    wall_=wall;mono_=mono;return true;
}
AuthLocalClockView AuthLocalClock::view(int64_t wall,uint64_t ms,uint64_t mono) const noexcept {
    AuthLocalClockView v{};v.raw_local_seconds=wall;v.offset_minutes=offset_minutes_;v.consistent=auth_clock_consistent(wall,ms);
    if(v.consistent){v.unix_seconds=wall-int64_t(offset_minutes_)*60;v.consistent=auth_wall_clock_plausible(v.unix_seconds); }
    if(!v.consistent||!wall_||mono<mono_||wall<wall_)return v;
    const auto elapsed=mono-mono_,advance=static_cast<uint64_t>(wall-wall_);
    v.confirmed=(elapsed>=advance?elapsed-advance:advance-elapsed)<=3;
    return v;
}
AuthMetadataResult auth_probe_if_clock_valid(const char* ca, int64_t seconds) noexcept {
    if (!auth_wall_clock_plausible(seconds)) return {AuthMetadataStatus::clock_invalid};
    return probe_public_identity_metadata(ca);
}
}
