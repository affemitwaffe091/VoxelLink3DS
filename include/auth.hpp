#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <string>
#include <vector>

namespace mc {
struct OnlineChatCertificate779;
using ChatSignature779=std::array<uint8_t,256>;
struct ChatSignRequest779 {
    std::array<uint8_t,16> session_uuid{};
    uint32_t index=0;
    uint64_t stamp=0;
    std::string text;
    std::vector<ChatSignature779> last_seen;
    bool command_argument=false;
};
struct ChatSignResult779 { uint64_t salt=0; ChatSignature779 signature{}; };
// No bearer token, device secret, password or client secret crosses this ABI.
// A real provider owns the credentials, destroys them on discard(), and must be
// provisioned for the application's own approved client registration.
enum class AuthStep : uint8_t {
    device_start, device_poll, xbox_user, xbox_service, minecraft_token,
    ownership, profile, microsoft_refresh, session_join, profile_certificate
};
enum class AuthSessionDigest : uint8_t { legacy_signed_hex, protocol779_base32hex };
enum class AuthReplyCode : uint8_t {
    ok, pending, slow_down, temporary, declined, expired, not_owned,
    invalid, not_provisioned, restricted
};
enum class AuthSecurity : uint8_t { no_connection, verified_https, rejected };
enum class AuthDetail : uint8_t { none, network, tls, http_status, invalid_json, invalid_schema, minecraft_exchange_forbidden, minecraft_service_forbidden, xbox_account_restricted, xbox_policy_restricted, xbox_token_rejected, xbox_service_unavailable, minecraft_app_registration_invalid, non_json_response, certificate_time, certificate_key, certificate_signature };
struct AuthProfile {
    std::array<char,33> uuid{};
    std::array<char,17> name{};
};
enum class AuthVerificationUri:uint8_t { device_login, consumer_link, invalid };
// Map only exact HTTPS Microsoft-owned sign-in URIs; never store/display a
// response URL, query, fragment, userinfo, arbitrary redirect or message.
constexpr AuthVerificationUri auth_verification_uri(std::string_view uri) noexcept {
    return uri=="https://microsoft.com/devicelogin"?AuthVerificationUri::device_login:
           uri=="https://www.microsoft.com/link"?AuthVerificationUri::consumer_link:AuthVerificationUri::invalid;
}
struct AuthPrompt {
    // Public, locally displayed only (never forwarded or stored in logs).
    std::array<char,33> code{};
    // Only locally fixed Microsoft verification URIs are displayed.
    static constexpr const char* verification_uri = "https://microsoft.com/devicelogin";
    uint64_t deadline_s = 0;
    AuthVerificationUri uri=AuthVerificationUri::device_login;
    const char* display_uri()const noexcept {return uri==AuthVerificationUri::consumer_link?"https://www.microsoft.com/link":uri==AuthVerificationUri::device_login?verification_uri:"";}
};
enum class AuthGoal : uint8_t { gameplay, microsoft_identity_only };
struct AuthConfig {
    std::array<char,37> client_id{}; // Dedicated VoxelLink3DS registration; no default.
    bool allow_refresh = false;     // Allow provider-managed renewal.
    AuthGoal goal = AuthGoal::gameplay;
};
struct AuthRequest {
    AuthStep step;
    uint64_t generation;
    std::string_view client_id;
    bool allow_refresh;
    std::string_view server_hash; // Only for session_join.
    AuthSessionDigest digest_format = AuthSessionDigest::legacy_signed_hex;
    AuthGoal goal = AuthGoal::gameplay;
};
struct AuthReply {
    AuthReplyCode code = AuthReplyCode::invalid;
    AuthSecurity security = AuthSecurity::no_connection;
    // Typed, bounded data; provider must parse strictly and validate identity,
    // service audience, entitlements, expiration, and real TLS before success.
    std::array<char,33> user_code{};
    uint32_t expires_in_s = 0;
    uint32_t interval_s = 0;
    AuthProfile profile{};
    bool owns_java = false;
    // Safe scalar-only diagnosis; no body, header, token or account data.
    uint16_t http_status=0;
    AuthDetail detail=AuthDetail::none;
    AuthVerificationUri uri=AuthVerificationUri::device_login;
    uint32_t aadsts_code=0; // allowlisted Microsoft error number only
};
class AuthTransport {
public:
    virtual ~AuthTransport() = default;
    // This is a provisioned-provider decision, not a way to self-approve.
    virtual bool approved_registration(std::string_view client_id) const = 0;
    virtual bool has_saved_account()const{return false;}
    virtual AuthReply exchange(const AuthRequest& request) = 0;
    virtual void discard(uint64_t generation) noexcept = 0;
    virtual bool requires_profile_certificate()const{return false;}
    virtual bool public_chat_certificate(OnlineChatCertificate779&)const{return false;}
    virtual bool sign_chat(const ChatSignRequest779&,ChatSignResult779&){return false;}
};
// Default production transport remains disabled pending provider agreements.
class UnavailableAuthTransport final : public AuthTransport {
public:
    bool approved_registration(std::string_view) const override { return false; }
    AuthReply exchange(const AuthRequest&) override { return {}; }
    void discard(uint64_t) noexcept override {}
};
enum class AuthStatus : uint8_t {
    idle, starting, waiting_for_browser, exchanging_xbox, exchanging_service,
    verifying_ownership, loading_profile, ready, refreshing, failed, cancelled, identity_verified
};
enum class AuthError : uint8_t {
    none, user_action_required, invalid_registration, provider_required,
    invalid_response, tls_rejected, authorization_declined, expired,
    not_owned, network_unavailable, clock_error, account_restricted, certificate_invalid
};
enum class AuthJoin : uint8_t { accepted, not_ready, invalid_request, wait, refused };
class AuthFlow {
public:
    explicit AuthFlow(AuthTransport& provider) noexcept : provider_(provider) {}
    ~AuthFlow();
    AuthFlow(const AuthFlow&) = delete;
    AuthFlow& operator=(const AuthFlow&) = delete;
    // Must be called only after a local explicit sign-in action. No automatic
    // device-code acquisition. Each tick performs at most one bounded exchange.
    bool begin(const AuthConfig&, uint64_t monotonic_now_s, bool local_user_action);
    AuthStatus tick(uint64_t monotonic_now_s);
    void cancel() noexcept;
    AuthStatus status() const noexcept { return status_; }
    AuthError error() const noexcept { return error_; }
    const AuthPrompt* prompt() const noexcept;
    const AuthProfile* profile() const noexcept;
    uint64_t next_action_s() const noexcept { return next_s_; }
    AuthStep last_step()const noexcept{return last_step_;}
    uint16_t last_http_status()const noexcept{return last_http_status_;}
    AuthDetail last_detail()const noexcept{return last_detail_;}
    uint32_t last_aadsts_code()const noexcept{return last_aadsts_code_;}
    bool public_chat_certificate(OnlineChatCertificate779& out)const{return active_&&status_==AuthStatus::ready&&provider_.public_chat_certificate(out);}
    bool sign_chat(const ChatSignRequest779& r,ChatSignResult779& out){return active_&&status_==AuthStatus::ready&&provider_.sign_chat(r,out);}
    // Call only during a user-requested gameplay session; the provider controls
    // which authenticated profile may join. Never accepts arbitrary tokens.
    AuthJoin authorize_session(std::string_view server_hash, uint64_t monotonic_now_s,
                               bool locally_requested_gameplay,
                               AuthSessionDigest format = AuthSessionDigest::legacy_signed_hex);
private:
    AuthTransport& provider_;
    AuthConfig config_{};
    AuthStatus status_ = AuthStatus::idle;
    AuthError error_ = AuthError::none;
    AuthStep step_ = AuthStep::device_start,last_step_=AuthStep::device_start;
    uint32_t last_aadsts_code_=0;uint16_t last_http_status_=0;AuthDetail last_detail_=AuthDetail::none;
    AuthPrompt prompt_{};
    AuthProfile profile_{};
    uint64_t generation_ = 0, last_now_ = 0, next_s_ = 0, deadline_s_ = 0;
    uint64_t token_expiry_s_ = 0, last_join_s_ = 0;
    uint32_t poll_interval_s_ = 5, temporary_failures_ = 0;
    bool active_ = false, join_attempted_ = false;
    bool monotonic(uint64_t now);
    void fail(AuthError error) noexcept;
    void erase() noexcept;
    void transition(AuthStep, AuthStatus, uint64_t now) noexcept;
};
const char* auth_error_text(AuthError) noexcept;
const char* auth_step_text(AuthStep)noexcept;
const char* auth_detail_text(AuthDetail)noexcept;
} // namespace mc
