#include "chat_utf8.hpp"
#ifdef __3DS__
#include "account_save.hpp"
#endif
#include "auth_worker.hpp"
#include <algorithm>
#include <limits>
namespace mc {
AuthPanelView AuthSnapshot::view()const noexcept{
    AuthPanelView v;
    v.status=status;v.notice=notice;v.goal=goal;v.error=error;
    v.prompt=has_prompt?&prompt:nullptr;v.profile=has_profile?&profile:nullptr;
    v.sign_in_enabled=sign_in&&!busy;v.cancel_enabled=cancel||busy;
    v.sign_out_enabled=sign_out&&!busy;v.tls_enabled=!busy;
    return v;
}
void AuthWorker::publish_locked(){
    auto v=panel_.view();snapshot_={};
    snapshot_.status=v.status;snapshot_.notice=v.notice;snapshot_.goal=v.goal;
    snapshot_.error=v.error;snapshot_.sign_in=v.sign_in_enabled;snapshot_.cancel=v.cancel_enabled;
    snapshot_.last_step=flow_.last_step();snapshot_.last_http_status=flow_.last_http_status();snapshot_.last_detail=flow_.last_detail();snapshot_.last_aadsts_code=flow_.last_aadsts_code();
    snapshot_.sign_out=v.sign_out_enabled;
    if(v.prompt){snapshot_.prompt=*v.prompt;snapshot_.has_prompt=true;}
    if(v.profile){snapshot_.profile=*v.profile;snapshot_.has_profile=true;}
    snapshot_.busy=busy_;
}
void AuthWorker::configure(const AuthConfig& c,bool verified,bool approved){
    std::lock_guard<AuthMailboxMutex> lock(mutex_);
    // Pre-start configuration only.
    if(started_||busy_||stopping_||stopped_)return;
    panel_.configure(c,verified,approved);pending_=AuthPanelAction::none;tls_=false;
    ++generation_;join_={};join_certificate_={};sign_={};publish_locked();
}
bool AuthWorker::submit(AuthPanelAction action,bool local){
    if(!local||action==AuthPanelAction::none)return false;
    std::lock_guard<AuthMailboxMutex> lock(mutex_);
    if(stopping_||stopped_)return false;
    if(action==AuthPanelAction::cancel||action==AuthPanelAction::sign_out){
#ifdef __3DS__
        if(action==AuthPanelAction::sign_out){if(busy_||!account::forget())return false;}
#endif
        ++generation_;pending_=action;tls_=false;join_={};join_certificate_={};sign_={};
        // Don't expose a stale prompt while a bounded request is retiring.
        snapshot_={};snapshot_.status=AuthStatus::cancelled;snapshot_.busy=busy_;
        return true;
    }
    if(busy_||pending_!=AuthPanelAction::none)return false;
    if(action==AuthPanelAction::sign_in){if(!snapshot_.sign_in||generation_==std::numeric_limits<uint64_t>::max())return false;++generation_;join_={};join_certificate_={};sign_={};}
    pending_=action;
    return true;
}
void AuthWorker::service(uint64_t now){
    AuthPanelAction action;
    uint64_t generation;JoinRequest join_request{};SignJob sign_job{};
    {
        std::lock_guard<AuthMailboxMutex> lock(mutex_);
        if(stopped_||busy_)return;
        started_=true;busy_=true;snapshot_.busy=true;
        action=stopping_?AuthPanelAction::cancel:pending_;
        pending_=AuthPanelAction::none;generation=generation_;
        if(!stopping_&&join_.queued&&action==AuthPanelAction::none){join_request=join_;join_.queued=false;}
        if(!stopping_&&sign_.queued&&action==AuthPanelAction::none&&!join_request.ticket){sign_job=sign_;sign_.queued=false;}
    }
    if(action!=AuthPanelAction::none)panel_.activate(action,now,true);
    panel_.tick(now);
    AuthJoinReceipt join_reply=AuthJoinReceipt::refused;AuthJoinDiagnostic diagnostic{};OnlineChatCertificate779 certificate{};
    bool dispatch_join=false;
    if(join_request.ticket&&join_request.epoch==generation){
        std::lock_guard<AuthMailboxMutex> lock(mutex_);
        // Cancellation/peer closure during the preceding bounded panel tick
        // must retire the queued request before starting a new service call.
        dispatch_join=!stopping_&&generation_==generation&&join_.ticket==join_request.ticket&&join_.epoch==generation&&join_.receipt==AuthJoinReceipt::pending;
    }
    if(dispatch_join){
        const auto* profile=flow_.profile();
        if(profile&&profile->uuid==join_request.profile.uuid&&profile->name==join_request.profile.name){
            // Exactly one bounded attempt. Transient refusal requires a new
            // explicit connection action; never retry silently or unbounded.
            diagnostic.dispatched=true;diagnostic.reason=flow_.authorize_session(join_request.digest.data(),now,true,join_request.format);diagnostic.http=flow_.last_http_status();diagnostic.detail=flow_.last_detail();
            if(diagnostic.reason==AuthJoin::accepted){join_reply=AuthJoinReceipt::accepted;flow_.public_chat_certificate(certificate);}
        }
    }
    AuthJoinReceipt sign_reply=AuthJoinReceipt::refused;
    if(sign_job.ticket&&sign_job.epoch==generation&&flow_.sign_chat(sign_job.request,sign_job.result))sign_reply=AuthJoinReceipt::accepted;
    const bool probe=panel_.take_tls_probe_request();
    {
        std::lock_guard<AuthMailboxMutex> lock(mutex_);
        if(stopping_||generation!=generation_){
            // Cancellation races do not publish failed/stale login credentials.
            panel_.activate(AuthPanelAction::cancel,now,true);
            pending_=AuthPanelAction::none;tls_=false;join_={};join_certificate_={};sign_={};
            if(stopping_)stopped_=true;
        }else {tls_|=probe;if(join_request.ticket&&join_.ticket==join_request.ticket&&join_.epoch==generation){join_.receipt=join_reply;join_.diagnostic=diagnostic;join_certificate_=std::move(certificate);}}
        if(!stopping_&&generation==generation_&&sign_job.ticket&&sign_.ticket==sign_job.ticket&&sign_.epoch==generation){
            sign_.receipt=sign_reply;sign_.result=sign_job.result;sign_.request={};
        }
        busy_=false;publish_locked();
    }
}
AuthSnapshot AuthWorker::snapshot()const{
    std::lock_guard<AuthMailboxMutex> lock(mutex_);return snapshot_;
}
bool AuthWorker::take_tls_request(){
    std::lock_guard<AuthMailboxMutex> lock(mutex_);bool result=tls_;tls_=false;return result;
}
void AuthWorker::stop(){
    std::lock_guard<AuthMailboxMutex> lock(mutex_);
    if(stopped_||stopping_)return;
    stopping_=true;++generation_;pending_=AuthPanelAction::cancel;tls_=false;join_={};join_certificate_={};sign_={};
    snapshot_={};snapshot_.status=AuthStatus::cancelled;snapshot_.busy=busy_;
}
bool AuthWorker::online_profile(AuthProfile& out,uint64_t& epoch)const{
    std::lock_guard<AuthMailboxMutex> lock(mutex_);out={};epoch=0;
    if(stopping_||stopped_||snapshot_.goal!=AuthGoal::gameplay||snapshot_.status!=AuthStatus::ready||!snapshot_.has_profile||!generation_)return false;
    out=snapshot_.profile;epoch=generation_;return true;
}
bool AuthWorker::request_session_join(const AuthProfile& expected,uint64_t epoch,std::string_view digest,uint64_t& ticket,bool local,AuthSessionDigest format){
    ticket=0;if(!local||!epoch||digest.empty()||digest.size()>41)return false;
    if(format==AuthSessionDigest::protocol779_base32hex){if(digest.size()!=40)return false;for(char c:digest)if(!((c>='0'&&c<='9')||(c>='A'&&c<='V')))return false;}
    else if(format==AuthSessionDigest::legacy_signed_hex){auto value=digest;if(value.front()=='-')value.remove_prefix(1);if(value.empty()||value.size()>40)return false;for(char c:value)if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')||(c>='A'&&c<='F')))return false;}
    else return false;
    std::lock_guard<AuthMailboxMutex> lock(mutex_);
    if(stopping_||stopped_||pending_!=AuthPanelAction::none||epoch!=generation_||snapshot_.goal!=AuthGoal::gameplay||snapshot_.status!=AuthStatus::ready||!snapshot_.has_profile||snapshot_.profile.uuid!=expected.uuid||snapshot_.profile.name!=expected.name||join_.receipt==AuthJoinReceipt::pending||ticket_counter_==std::numeric_limits<uint64_t>::max())return false;
    join_={};join_certificate_={};sign_={};join_.epoch=epoch;join_.ticket=++ticket_counter_;join_.profile=expected;join_.format=format;join_.receipt=AuthJoinReceipt::pending;join_.queued=true;std::copy(digest.begin(),digest.end(),join_.digest.begin());ticket=join_.ticket;return true;
}
AuthJoinReceipt AuthWorker::session_join_result(uint64_t ticket)const{
    std::lock_guard<AuthMailboxMutex> lock(mutex_);
    if(!ticket||join_.ticket!=ticket||join_.epoch!=generation_||stopping_||stopped_||snapshot_.status!=AuthStatus::ready||!snapshot_.has_profile)return AuthJoinReceipt::refused;
    return join_.receipt;
}
AuthJoinDiagnostic AuthWorker::session_join_diagnostic(uint64_t ticket)const{
    std::lock_guard<AuthMailboxMutex> lock(mutex_);
    if(!ticket||join_.ticket!=ticket||join_.epoch!=generation_||stopping_||stopped_||join_.receipt==AuthJoinReceipt::pending)return {};
    return join_.diagnostic;
}

void AuthWorker::cancel_session_join(uint64_t ticket){
    std::lock_guard<AuthMailboxMutex> lock(mutex_);if(ticket&&join_.ticket==ticket){join_={};join_certificate_={};sign_={};}
}
bool AuthWorker::online_chat_certificate(uint64_t epoch,OnlineChatCertificate779& out)const{
    std::lock_guard<AuthMailboxMutex> lock(mutex_);out={};
    if(stopping_||stopped_||!epoch||epoch!=generation_||join_.epoch!=epoch||join_.receipt!=AuthJoinReceipt::accepted||snapshot_.status!=AuthStatus::ready||!snapshot_.has_profile||!join_certificate_.expires_at_ms||join_certificate_.public_key_der.empty()||join_certificate_.signature.empty())return false;
    out=join_certificate_;return true;
}
bool AuthWorker::request_chat_signature(uint64_t epoch,const ChatSignRequest779& request,uint64_t& ticket){
    ticket=0;std::lock_guard<AuthMailboxMutex> lock(mutex_);
    if(stopping_||stopped_||!epoch||epoch!=generation_||snapshot_.status!=AuthStatus::ready||pending_!=AuthPanelAction::none||
       sign_.receipt==AuthJoinReceipt::pending||!valid_chat_utf8(request.text)||request.last_seen.size()>20||
       ticket_counter_==std::numeric_limits<uint64_t>::max())return false;
    sign_={};sign_.ticket=++ticket_counter_;sign_.epoch=epoch;sign_.request=request;sign_.receipt=AuthJoinReceipt::pending;sign_.queued=true;ticket=sign_.ticket;return true;
}
AuthJoinReceipt AuthWorker::chat_signature_result(uint64_t ticket,ChatSignResult779& out){
    std::lock_guard<AuthMailboxMutex> lock(mutex_);
    if(!ticket||sign_.ticket!=ticket||sign_.epoch!=generation_||stopping_||stopped_)return AuthJoinReceipt::refused;
    if(sign_.receipt==AuthJoinReceipt::accepted)out=sign_.result;
    return sign_.receipt;
}
void AuthWorker::cancel_chat_signature(uint64_t ticket){std::lock_guard<AuthMailboxMutex> lock(mutex_);if(ticket&&sign_.ticket==ticket)sign_={};}
bool AuthWorker::stopped()const{std::lock_guard<AuthMailboxMutex> lock(mutex_);return stopped_;}
}
