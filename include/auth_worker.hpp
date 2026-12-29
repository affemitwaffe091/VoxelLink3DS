#pragma once
#include "auth_panel.hpp"
#include <mutex>
#ifdef __3DS__
#include <3ds.h>
#endif
namespace mc {
#ifdef __3DS__
class AuthMailboxMutex {
public:
    AuthMailboxMutex(){LightLock_Init(&lock_);}
    void lock(){LightLock_Lock(&lock_);}
    void unlock(){LightLock_Unlock(&lock_);}
private:
    LightLock lock_{};
};
#else
using AuthMailboxMutex=std::mutex;
#endif
// Owned UI snapshot; no borrowed worker pointer. Display only in local auth UI.
struct AuthSnapshot {
    AuthStatus status=AuthStatus::idle;
    AuthPanelNotice notice=AuthPanelNotice::none;
    AuthGoal goal=AuthGoal::gameplay;
    const char* error=nullptr;
    AuthPrompt prompt{};
    AuthProfile profile{};
    bool has_prompt=false,has_profile=false,sign_in=false,cancel=false,sign_out=false,busy=false;
    AuthPanelView view() const noexcept;
};
// One worker thread calls service(); UI submits commands and takes snapshot.
// Caller configures before start and joins worker before destruction. Only
// worker accesses AuthFlow/transport. Cancel invalidates output immediately,
// suppresses any in-flight prompt/result and retires provider at next boundary.
class AuthWorker {
public:
    explicit AuthWorker(AuthTransport& provider):flow_(provider),panel_(flow_){}
    void configure(const AuthConfig&,bool registration_verified,bool game_approved);
    bool submit(AuthPanelAction, bool locally_pressed);
    void service(uint64_t monotonic_now);
    AuthSnapshot snapshot() const;
    bool take_tls_request();
    void stop();
    bool stopped()const;
private:
    AuthFlow flow_;
    AuthPanel panel_;
    mutable AuthMailboxMutex mutex_;
    AuthSnapshot snapshot_{};
    AuthPanelAction pending_=AuthPanelAction::none;
    uint64_t generation_=0;
    bool started_=false,busy_=false,stopping_=false,stopped_=false,tls_=false;
    void publish_locked();
};
}
