#pragma once
#include "auth.hpp"
#include "auth_https.hpp"
#include <cstdint>

namespace mc {
enum class AuthPanelAction : uint8_t { none, sign_in, cancel, sign_out, tls_probe };
enum class AuthPanelNotice : uint8_t { none, registration_required, review_pending, provider_required, clock_invalid, tls_probe_requested };
struct AuthPanelView {
    AuthStatus status = AuthStatus::idle;
    AuthGoal goal = AuthGoal::gameplay;
    AuthPanelNotice notice = AuthPanelNotice::none;
    const char* error = nullptr;
    const AuthPrompt* prompt = nullptr;
    const AuthProfile* profile = nullptr;
    bool sign_in_enabled = false;
    bool cancel_enabled = false;
    bool sign_out_enabled = false;
    bool tls_enabled = true;
};
class AuthPanel {
public:
    explicit AuthPanel(AuthFlow& flow) noexcept : flow_(flow) {}
    void configure(const AuthConfig& config, bool owner_registration_verified,
                   bool game_service_review_approved);
    void activate(AuthPanelAction, uint64_t monotonic_now, bool locally_pressed);
    void tick(uint64_t monotonic_now);
    AuthPanelView view() const noexcept;
    // Worker queue: explicit local action only; no automatic TLS probe.
    bool take_tls_probe_request() noexcept;
private:
    AuthFlow& flow_;
    AuthConfig config_{};
    bool registered_ = false, approved_ = false, probe_ = false;
    AuthPanelNotice notice_ = AuthPanelNotice::none;
};
// Local panel only. Stages are generic and carry no account identifiers.
const char* auth_panel_stage(AuthStatus) noexcept;
bool auth_panel_may_close(const AuthPanelView&) noexcept;
uint64_t auth_prompt_remaining(const AuthPanelView&,uint64_t monotonic_now) noexcept;
enum class AuthPrivateVisual:uint8_t { hidden,device_code,profile_name };
// Tracks only whether sensitive pixels were drawn, never their contents.
// The owner must clear the bottom console immediately on release, modal exit,
// status change or expiration, even while the GPU frame queue is busy.
AuthPrivateVisual auth_private_visual(const AuthPanelView&,uint64_t monotonic_now,bool local_reveal) noexcept;
class AuthPrivateScreen {
    AuthPrivateVisual drawn_=AuthPrivateVisual::hidden;
public:
    bool exposed()const noexcept{return drawn_!=AuthPrivateVisual::hidden;}
    void recorded(AuthPrivateVisual v)noexcept{drawn_=v;}
    bool needs_clear(const AuthPanelView& v,uint64_t now,bool local_reveal,bool focused)const noexcept{
        return exposed()&&(!focused||auth_private_visual(v,now,local_reveal)!=drawn_);
    }
    void cleared()noexcept{drawn_=AuthPrivateVisual::hidden;}
};
AuthPanelAction auth_panel_touch(uint16_t x, uint16_t y) noexcept;
// A conservative clock preflight is not TLS certificate verification.
bool auth_wall_clock_plausible(int64_t unix_seconds) noexcept;
// Compare POSIX clock with documented 3DS millis-since-1900 epoch.
bool auth_clock_consistent(int64_t unix_seconds,uint64_t milliseconds_since_1900) noexcept;
struct AuthLocalClockView {int64_t unix_seconds=0;bool consistent=false;bool confirmed=false;int64_t raw_local_seconds=0;int offset_minutes=0;};
// Clock editing is local-only, separate from account sign-in/worker actions.
inline bool auth_panel_clock_adjustable(const AuthPanelView& panel,const AuthLocalClockView& clock) noexcept{
    return clock.consistent&&!panel.cancel_enabled&&(panel.status==AuthStatus::idle||panel.status==AuthStatus::cancelled||panel.status==AuthStatus::failed);
}
inline int auth_panel_clock_touch(const AuthPanelView& panel,const AuthLocalClockView& clock,uint16_t x,uint16_t y) noexcept{
    if(!auth_panel_clock_adjustable(panel,clock))return 0;
    const unsigned top=panel.status==AuthStatus::failed?151u:118u;if(y<top||y>=top+17)return 0;
    constexpr int changes[]={-60,-15,15,60};for(unsigned i=0;i<4;++i){const unsigned left=18+72*i;if(x>=left&&x<left+68)return changes[i];}return 0;
}
// An explicit local comparison against an independent clock, never a TLS bypass.
class AuthLocalClock {
    int64_t wall_=0; uint64_t mono_=0;int offset_minutes_=0;
public:
    bool set_offset_minutes(int minutes,bool local) noexcept;
    int offset_minutes()const noexcept{return offset_minutes_;}
    bool confirm(int64_t unix_seconds,uint64_t milliseconds_since_1900,uint64_t monotonic_now,bool local) noexcept;
    AuthLocalClockView view(int64_t unix_seconds,uint64_t milliseconds_since_1900,uint64_t monotonic_now) const noexcept;
    void clear() noexcept {wall_=0;mono_=0;}
};
AuthMetadataResult auth_probe_if_clock_valid(const char* trusted_ca_file,
                                              int64_t unix_seconds) noexcept;
#ifdef __3DS__
// Native RGB565 bottom-screen panel, using the existing framebuffer.
AuthPanelAction auth_panel_3ds_input(uint32_t keys_down) noexcept;
// Reveal private code/profile only while explicitly requested by local owner.
// Never capture or export this screen during authentication.
struct AuthSnapshot;
void auth_panel_3ds_draw(const AuthSnapshot&,uint64_t monotonic_now,bool reveal_private,AuthLocalClockView clock,bool provider_ready,const char* local_note) noexcept;
void auth_panel_3ds_clear() noexcept;
#endif
}
