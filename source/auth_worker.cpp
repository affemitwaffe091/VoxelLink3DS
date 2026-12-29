#include "auth_worker.hpp"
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
    ++generation_;publish_locked();
}
bool AuthWorker::submit(AuthPanelAction action,bool local){
    if(!local||action==AuthPanelAction::none)return false;
    std::lock_guard<AuthMailboxMutex> lock(mutex_);
    if(stopping_||stopped_)return false;
    if(action==AuthPanelAction::cancel||action==AuthPanelAction::sign_out){
        ++generation_;pending_=action;tls_=false;
        // Don't expose a stale prompt while a bounded request is retiring.
        snapshot_={};snapshot_.status=AuthStatus::cancelled;snapshot_.busy=busy_;
        return true;
    }
    if(busy_||pending_!=AuthPanelAction::none)return false;
    if(action==AuthPanelAction::sign_in&&!snapshot_.sign_in)return false;
    pending_=action;
    return true;
}
void AuthWorker::service(uint64_t now){
    AuthPanelAction action;
    uint64_t generation;
    {
        std::lock_guard<AuthMailboxMutex> lock(mutex_);
        if(stopped_||busy_)return;
        started_=true;busy_=true;snapshot_.busy=true;
        action=stopping_?AuthPanelAction::cancel:pending_;
        pending_=AuthPanelAction::none;generation=generation_;
    }
    if(action!=AuthPanelAction::none)panel_.activate(action,now,true);
    panel_.tick(now);
    const bool probe=panel_.take_tls_probe_request();
    {
        std::lock_guard<AuthMailboxMutex> lock(mutex_);
        if(stopping_||generation!=generation_){
            // Cancellation races do not publish failed/stale login credentials.
            panel_.activate(AuthPanelAction::cancel,now,true);
            pending_=AuthPanelAction::none;tls_=false;
            if(stopping_)stopped_=true;
        }else tls_|=probe;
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
    stopping_=true;++generation_;pending_=AuthPanelAction::cancel;tls_=false;
    snapshot_={};snapshot_.status=AuthStatus::cancelled;snapshot_.busy=busy_;
}
bool AuthWorker::stopped()const{std::lock_guard<AuthMailboxMutex> lock(mutex_);return stopped_;}
}
