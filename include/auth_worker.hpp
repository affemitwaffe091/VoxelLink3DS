#pragma once
#include "auth_panel.hpp"
#include "online_join779.hpp"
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
    AuthStep last_step=AuthStep::device_start;uint16_t last_http_status=0;uint32_t last_aadsts_code=0;AuthDetail last_detail=AuthDetail::none;
    bool has_prompt=false,has_profile=false,sign_in=false,cancel=false,sign_out=false,busy=false;
    AuthPanelView view() const noexcept;
};
// One worker thread calls service(); UI submits commands and takes snapshot.
// Caller configures before start and joins worker before destruction. Only
// worker accesses AuthFlow/transport. Cancel invalidates output immediately,
// suppresses any in-flight prompt/result and retires provider at next boundary.
class AuthWorker final : public OnlineJoin779 {
public:
    explicit AuthWorker(AuthTransport& provider):flow_(provider),panel_(flow_){}
    void configure(const AuthConfig&,bool registration_verified,bool game_approved);
    bool submit(AuthPanelAction, bool locally_pressed);
    void service(uint64_t monotonic_now);
    AuthSnapshot snapshot() const;
    bool take_tls_request();
    void stop();
    bool stopped()const;
    bool online_profile(AuthProfile&,uint64_t& epoch)const override;
    bool request_session_join(const AuthProfile&,uint64_t expected_epoch,std::string_view digest,uint64_t& ticket,bool locally_requested,AuthSessionDigest format=AuthSessionDigest::protocol779_base32hex)override;
    AuthJoinReceipt session_join_result(uint64_t ticket)const override;
    AuthJoinDiagnostic session_join_diagnostic(uint64_t ticket)const override;
    void cancel_session_join(uint64_t ticket)override;
    bool online_chat_certificate(uint64_t expected_epoch,OnlineChatCertificate779&)const override;
    bool request_chat_signature(uint64_t,const ChatSignRequest779&,uint64_t&)override;
    AuthJoinReceipt chat_signature_result(uint64_t,ChatSignResult779&)override;
    void cancel_chat_signature(uint64_t)override;
private:
    AuthFlow flow_;
    AuthPanel panel_;
    mutable AuthMailboxMutex mutex_;
    AuthSnapshot snapshot_{};
    AuthPanelAction pending_=AuthPanelAction::none;
    uint64_t generation_=0,ticket_counter_=0;
    struct JoinRequest {uint64_t ticket=0,epoch=0;std::array<char,42> digest{};AuthProfile profile{};AuthSessionDigest format=AuthSessionDigest::protocol779_base32hex;AuthJoinReceipt receipt=AuthJoinReceipt::refused;bool queued=false;AuthJoinDiagnostic diagnostic{};};
    JoinRequest join_{};OnlineChatCertificate779 join_certificate_{};
    struct SignJob {uint64_t ticket=0,epoch=0;ChatSignRequest779 request;ChatSignResult779 result;AuthJoinReceipt receipt=AuthJoinReceipt::refused;bool queued=false;};
    SignJob sign_{};
    bool started_=false,busy_=false,stopping_=false,stopped_=false,tls_=false;
    void publish_locked();
};
}
