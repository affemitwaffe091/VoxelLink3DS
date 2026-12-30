#pragma once
#include "auth_worker.hpp"
namespace mc {
// The two clocks may share a source. The human must independently compare
// displayed UTC before confirming. Uptime must be monotonic, not wall time.
struct AuthClockSample {
    int64_t unix_seconds=0;
    uint64_t since1900_ms=0,uptime_ms=0;
};
enum class AuthReadinessState : uint8_t { idle, confirm_utc, queued, running, complete, cancelled };
struct AuthReadinessView {
    AuthReadinessState state=AuthReadinessState::idle;
    AuthClockSample displayed{};
    AuthMetadataResult result{};
};
class AuthReadiness {
public:
    bool prepare(AuthClockSample now,bool local) noexcept;
    bool confirm(AuthClockSample now,bool local) noexcept;
    void cancel() noexcept;
    // Dedicated worker exclusively. Global curl, ROMFS and SOC initialized
    // by caller before service. No account/cookie/token traffic.
    void service(AuthClockSample now) noexcept;
    AuthReadinessView snapshot() const noexcept;
private:
    mutable AuthMailboxMutex mutex_;
    AuthReadinessView view_{};
    uint64_t generation_=0;
    bool active_=false;
};
}
