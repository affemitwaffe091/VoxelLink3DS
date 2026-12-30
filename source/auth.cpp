#include "auth.hpp"
#include <algorithm>
#include <limits>

namespace mc {
namespace {
template<size_t N> std::string_view bounded(const std::array<char,N>& text) noexcept {
    size_t i = 0;
    for (; i < N && text[i]; ++i) {}
    if (i == N) return {};
    return {text.data(), i};
}
bool hex(char c) noexcept {
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') ||
           (c >= 'A' && c <= 'F');
}
bool valid_guid(std::string_view s) noexcept {
    if (s.size() != 36) return false;
    bool nonzero = false;
    for (size_t i = 0; i < s.size(); ++i) {
        if (i == 8 || i == 13 || i == 18 || i == 23) {
            if (s[i] != '-') return false;
        } else {
            if (!hex(s[i])) return false;
            nonzero |= s[i] != '0';
        }
    }
    return nonzero;
}
bool valid_prompt(std::string_view s) noexcept {
    if (s.size() < 4 || s.size() > 32 || s.front() == '-' || s.back() == '-') return false;
    for (char c : s) {
        if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-')) return false;
    }
    return true;
}
bool valid_profile(const AuthProfile& p) noexcept {
    const auto id = bounded(p.uuid), name = bounded(p.name);
    if (id.size() != 32 || name.size() < 3 || name.size() > 16) return false;
    bool nonzero = false;
    for (char c : id) {
        if (!hex(c)) return false;
        nonzero |= c != '0';
    }
    for (char c : name) {
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
              (c >= '0' && c <= '9') || c == '_')) return false;
    }
    return nonzero;
}
bool valid_hash(std::string_view h, AuthSessionDigest format) noexcept {
    if (format == AuthSessionDigest::protocol779_base32hex) {
        if (h.size() != 40) return false;
        for (char c : h) if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'V'))) return false;
        return true;
    }
    if (format != AuthSessionDigest::legacy_signed_hex) return false;
    if (!h.empty() && h.front() == '-') h.remove_prefix(1);
    if (h.empty() || h.size() > 40) return false;
    for (char c : h) if (!hex(c)) return false;
    return true;
}
constexpr uint64_t max_device_wait = 900, max_exchange_wait = 120,
                   max_token_life = 7*24*60*60, clock_headroom = max_token_life + 1000;
constexpr uint32_t max_poll_interval = 120, max_failures = 5;
} // namespace

AuthFlow::~AuthFlow() { erase(); }
void AuthFlow::erase() noexcept {
    if (active_) {
        provider_.discard(generation_);
        active_ = false;
    }
    prompt_ = {};
    profile_ = {};
    config_ = {};
    next_s_ = deadline_s_ = token_expiry_s_ = last_join_s_ = 0;
    join_attempted_ = false;
    poll_interval_s_ = 5;
    temporary_failures_ = 0;
}
void AuthFlow::fail(AuthError error) noexcept {
    erase();
    status_ = AuthStatus::failed;
    error_ = error;
}
void AuthFlow::cancel() noexcept {
    erase();
    status_ = AuthStatus::cancelled;
    error_ = AuthError::none;
}
bool AuthFlow::monotonic(uint64_t now) {
    if (now < last_now_ || now > std::numeric_limits<uint64_t>::max() - clock_headroom) {
        fail(AuthError::clock_error);
        return false;
    }
    last_now_ = now;
    return true;
}
bool AuthFlow::begin(const AuthConfig& config, uint64_t now, bool local_user_action) {
    // Don't disturb a working sign-in on an unsolicited begin call.
    if (!local_user_action) {
        if (!active_) fail(AuthError::user_action_required);
        return false;
    }
    erase();
    error_ = AuthError::none;
    if (config.goal == AuthGoal::microsoft_identity_only && config.allow_refresh) {
        fail(AuthError::invalid_registration); return false;
    }
    const auto id = bounded(config.client_id);
    if (!valid_guid(id)) { fail(AuthError::invalid_registration); return false; }
    if (!provider_.approved_registration(id)) { fail(AuthError::provider_required); return false; }
    if (!monotonic(now) || generation_ == std::numeric_limits<uint64_t>::max()) {
        fail(AuthError::clock_error); return false;
    }
    ++generation_;
    config_ = config;
    active_ = true;
    deadline_s_ = now + max_device_wait;
    transition(AuthStep::device_start, AuthStatus::starting, now);
    return true;
}
void AuthFlow::transition(AuthStep step, AuthStatus status, uint64_t now) noexcept {
    step_ = step;
    status_ = status;
    next_s_ = now;
    temporary_failures_ = 0;
}
AuthStatus AuthFlow::tick(uint64_t now) {
    if (!active_ || !monotonic(now)) return status_;
    if (status_ == AuthStatus::ready) {
        // Explicitly opted-in memory-only refresh; no credentials on SD.
        if (now < token_expiry_s_) return status_;
        if (!config_.allow_refresh) { fail(AuthError::expired); return status_; }
        deadline_s_ = now + max_exchange_wait;
        transition(AuthStep::microsoft_refresh, AuthStatus::refreshing, now);
    }
    if (now >= deadline_s_ ||
        ((step_ == AuthStep::ownership || step_ == AuthStep::profile) &&
         now >= token_expiry_s_)) {
        fail(AuthError::expired); return status_;
    }
    if (now < next_s_) return status_;

    const AuthReply reply = provider_.exchange({
        step_, generation_, bounded(config_.client_id), config_.allow_refresh, {},
        AuthSessionDigest::legacy_signed_hex, config_.goal
    });
    if (reply.security == AuthSecurity::rejected ||
        (reply.security != AuthSecurity::verified_https && reply.code != AuthReplyCode::temporary)) {
        fail(AuthError::tls_rejected); return status_;
    }
    if (reply.code == AuthReplyCode::temporary) {
        if (++temporary_failures_ > max_failures) {
            fail(AuthError::network_unavailable); return status_;
        }
        const uint32_t delay = 1u << temporary_failures_;
        next_s_ = now + (step_ == AuthStep::device_poll ?
                        std::max(delay, poll_interval_s_) : delay);
        return status_;
    }
    if (reply.code == AuthReplyCode::pending || reply.code == AuthReplyCode::slow_down) {
        if (step_ != AuthStep::device_poll) { fail(AuthError::invalid_response); return status_; }
        if (reply.code == AuthReplyCode::slow_down)
            poll_interval_s_ = std::min(max_poll_interval, poll_interval_s_ + 5);
        // Keep the larger interval if the provider requests longer waits.
        if (reply.interval_s > max_poll_interval) { fail(AuthError::invalid_response); return status_; }
        poll_interval_s_ = std::max(poll_interval_s_, reply.interval_s);
        next_s_ = now + poll_interval_s_;
        temporary_failures_ = 0;
        return status_;
    }
    switch (reply.code) {
        case AuthReplyCode::ok: break;
        case AuthReplyCode::declined: fail(AuthError::authorization_declined); return status_;
        case AuthReplyCode::expired: fail(AuthError::expired); return status_;
        case AuthReplyCode::not_owned: fail(AuthError::not_owned); return status_;
        case AuthReplyCode::not_provisioned: fail(AuthError::provider_required); return status_;
        default: fail(AuthError::invalid_response); return status_;
    }

    switch (step_) {
        case AuthStep::device_start:
            if (!valid_prompt(bounded(reply.user_code)) ||
                !reply.expires_in_s || reply.expires_in_s > max_device_wait ||
                !reply.interval_s || reply.interval_s > max_poll_interval) {
                fail(AuthError::invalid_response); break;
            }
            prompt_.code = reply.user_code;
            prompt_.deadline_s = deadline_s_ = now + reply.expires_in_s;
            poll_interval_s_ = std::max<uint32_t>(5, reply.interval_s);
            transition(AuthStep::device_poll, AuthStatus::waiting_for_browser, now);
            next_s_ = now + poll_interval_s_;
            break;
        case AuthStep::device_poll:
            if (config_.goal == AuthGoal::microsoft_identity_only) {
                erase(); // No Xbox/Minecraft calls or token retention for identity-only check.
                status_ = AuthStatus::identity_verified;
                break;
            }
            [[fallthrough]];
        case AuthStep::microsoft_refresh:
            prompt_ = {};
            deadline_s_ = now + max_exchange_wait;
            transition(AuthStep::xbox_user, AuthStatus::exchanging_xbox, now);
            break;
        case AuthStep::xbox_user:
            transition(AuthStep::xbox_service, AuthStatus::exchanging_xbox, now);
            break;
        case AuthStep::xbox_service:
            transition(AuthStep::minecraft_token, AuthStatus::exchanging_service, now);
            break;
        case AuthStep::minecraft_token:
            if (!reply.expires_in_s || reply.expires_in_s > max_token_life) {
                fail(AuthError::invalid_response); break;
            }
            token_expiry_s_ = now + reply.expires_in_s;
            transition(AuthStep::ownership, AuthStatus::verifying_ownership, now);
            break;
        case AuthStep::ownership:
            if (!reply.owns_java) { fail(AuthError::not_owned); break; }
            transition(AuthStep::profile, AuthStatus::loading_profile, now);
            break;
        case AuthStep::profile:
            if (!valid_profile(reply.profile) || now >= token_expiry_s_ ||
                (profile_.uuid[0] && bounded(profile_.uuid) != bounded(reply.profile.uuid))) {
                fail(AuthError::invalid_response); break;
            }
            profile_ = reply.profile;
            status_ = AuthStatus::ready;
            next_s_ = token_expiry_s_;
            temporary_failures_ = 0;
            break;
        case AuthStep::session_join:
            fail(AuthError::invalid_response);
            break;
    }
    return status_;
}
const AuthPrompt* AuthFlow::prompt() const noexcept {
    return status_ == AuthStatus::waiting_for_browser ? &prompt_ : nullptr;
}
const AuthProfile* AuthFlow::profile() const noexcept {
    return status_ == AuthStatus::ready ? &profile_ : nullptr;
}
AuthJoin AuthFlow::authorize_session(std::string_view server_hash, uint64_t now,
                                    bool locally_requested_gameplay, AuthSessionDigest format) {
    if (!locally_requested_gameplay || !valid_hash(server_hash, format)) return AuthJoin::invalid_request;
    if (!active_ || !monotonic(now) || status_ != AuthStatus::ready)
        return AuthJoin::not_ready;
    if (now >= token_expiry_s_) {
        // A direct join request must not leave an expired identity publicly
        // ready until some future worker tick. No refresh exchange occurs here.
        if (config_.allow_refresh) {
            deadline_s_ = now + max_exchange_wait;
            transition(AuthStep::microsoft_refresh, AuthStatus::refreshing, now);
        } else fail(AuthError::expired);
        return AuthJoin::not_ready;
    }
    if (join_attempted_ && now < last_join_s_ + 2) return AuthJoin::wait;
    join_attempted_ = true;
    last_join_s_ = now;
    const AuthReply reply = provider_.exchange({
        AuthStep::session_join, generation_, bounded(config_.client_id),
        config_.allow_refresh, server_hash, format, config_.goal
    });
    if (reply.security == AuthSecurity::rejected ||
        (reply.security != AuthSecurity::verified_https && reply.code != AuthReplyCode::temporary)) {
        fail(AuthError::tls_rejected); return AuthJoin::refused;
    }
    if (reply.code == AuthReplyCode::ok) return AuthJoin::accepted;
    if (reply.code == AuthReplyCode::temporary) return AuthJoin::wait;
    if (reply.code == AuthReplyCode::expired) fail(AuthError::expired);
    else if (reply.code == AuthReplyCode::not_owned) fail(AuthError::not_owned);
    else if (reply.code == AuthReplyCode::not_provisioned) fail(AuthError::provider_required);
    else if (reply.code == AuthReplyCode::declined) fail(AuthError::authorization_declined);
    else fail(AuthError::invalid_response);
    return AuthJoin::refused;
}
const char* auth_error_text(AuthError error) noexcept {
    switch (error) {
        case AuthError::none: return "No authentication error";
        case AuthError::user_action_required: return "Select sign-in on this device first";
        case AuthError::invalid_registration: return "Missing or invalid app registration";
        case AuthError::provider_required: return "Approved authentication provider required";
        case AuthError::invalid_response: return "Invalid authentication response";
        case AuthError::tls_rejected: return "Secure connection verification failed";
        case AuthError::authorization_declined: return "Authorization declined";
        case AuthError::expired: return "Sign-in expired";
        case AuthError::not_owned: return "Minecraft Java entitlement required";
        case AuthError::network_unavailable: return "Authentication service unavailable";
        case AuthError::clock_error: return "Invalid monotonic clock";
    }
    return "Unknown authentication error";
}
} // namespace mc
