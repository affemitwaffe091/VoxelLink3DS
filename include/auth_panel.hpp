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
AuthPanelAction auth_panel_touch(uint16_t x, uint16_t y) noexcept;
// A conservative clock preflight is not TLS certificate verification.
bool auth_wall_clock_plausible(int64_t unix_seconds) noexcept;
// Compare POSIX clock with documented 3DS millis-since-1900 epoch.
bool auth_clock_consistent(int64_t unix_seconds,uint64_t milliseconds_since_1900) noexcept;
AuthMetadataResult auth_probe_if_clock_valid(const char* trusted_ca_file,
                                              int64_t unix_seconds) noexcept;
#ifdef __3DS__
// Caller initializes bottom console. Call only while auth view has focus.
AuthPanelAction auth_panel_3ds_input(uint32_t keys_down) noexcept;
void auth_panel_3ds_draw(const AuthPanelView&) noexcept;
#endif
}
