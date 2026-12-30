#include "auth_readiness.hpp"
#include "auth_trust.hpp"
namespace mc {
namespace {
bool fresh(AuthClockSample shown,AuthClockSample now) noexcept {
    if(!auth_clock_consistent(shown.unix_seconds,shown.since1900_ms) ||
       !auth_clock_consistent(now.unix_seconds,now.since1900_ms) ||
       now.uptime_ms<shown.uptime_ms)return false;
    auto elapsed=now.uptime_ms-shown.uptime_ms;
    if(elapsed>30000 || now.unix_seconds<shown.unix_seconds)return false;
    auto actual=static_cast<uint64_t>(now.unix_seconds-shown.unix_seconds)*1000;
    return (actual>=elapsed?actual-elapsed:elapsed-actual)<=3000;
}
}
bool AuthReadiness::prepare(AuthClockSample now,bool local) noexcept {
    if(!local)return false;
    std::lock_guard<AuthMailboxMutex> lock(mutex_);
    if(active_||view_.state==AuthReadinessState::queued)return false;
    ++generation_;
    view_={};
    if(!auth_clock_consistent(now.unix_seconds,now.since1900_ms)){
        view_.state=AuthReadinessState::complete;
        view_.result={AuthMetadataStatus::clock_invalid};
        return false;
    }
    view_.state=AuthReadinessState::confirm_utc;
    view_.displayed=now;
    return true;
}
bool AuthReadiness::confirm(AuthClockSample now,bool local) noexcept {
    if(!local)return false;
    std::lock_guard<AuthMailboxMutex> lock(mutex_);
    if(active_||view_.state!=AuthReadinessState::confirm_utc)return false;
    if(!fresh(view_.displayed,now)){
        view_.state=AuthReadinessState::complete;
        view_.result={AuthMetadataStatus::clock_invalid};
        return false;
    }
    view_.state=AuthReadinessState::queued;
    return true;
}
void AuthReadiness::cancel() noexcept {
    std::lock_guard<AuthMailboxMutex> lock(mutex_);
    ++generation_;view_={};view_.state=AuthReadinessState::cancelled;
}
void AuthReadiness::service(AuthClockSample now) noexcept {
    uint64_t generation;
    {
        std::lock_guard<AuthMailboxMutex> lock(mutex_);
        if(active_||view_.state!=AuthReadinessState::queued)return;
        if(!fresh(view_.displayed,now)){
            view_.state=AuthReadinessState::complete;
            view_.result={AuthMetadataStatus::clock_invalid};
            return;
        }
        active_=true;generation=generation_;view_.state=AuthReadinessState::running;
    }
    AuthMetadataResult result{AuthMetadataStatus::invalid_trust_store};
    if(verify_reviewed_ca_bundle("romfs:/ca.pem"))
        result=auth_probe_if_clock_valid("romfs:/ca.pem",now.unix_seconds);
    {
        std::lock_guard<AuthMailboxMutex> lock(mutex_);
        active_=false;
        // A bounded active exchange may retire after cancel, but cannot
        // publish a result to the UI or start a second request.
        if(generation==generation_){
            view_.result=result;view_.state=AuthReadinessState::complete;
        }
    }
}
AuthReadinessView AuthReadiness::snapshot() const noexcept {
    std::lock_guard<AuthMailboxMutex> lock(mutex_);return view_;
}
}
