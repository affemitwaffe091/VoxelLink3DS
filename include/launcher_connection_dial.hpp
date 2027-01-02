#pragma once
#ifdef __3DS__
#include "connection_dial.hpp"
#include <3ds.h>
#include <memory>
#include <new>
namespace mc {
enum class LauncherDialPhase {none,status,online};
struct LauncherDialResult {
    LauncherDialPhase phase=LauncherDialPhase::none;
    uint64_t generation=0;
    std::unique_ptr<ConnectionDialJob> job;
};
// Main owns session/Protocol/auth, this slot owns only the credential-free
// dial worker and its one-shot connected socket. Cancellation retires UI
// immediately, but the job remains allocated until the resolver thread exits.
class LauncherConnectionDial {
    Thread thread_=nullptr;
    std::unique_ptr<ConnectionDialJob> job_;
    LauncherDialPhase phase_=LauncherDialPhase::none;
    uint64_t generation_=0;
    void join(){
        if(thread_){threadJoin(thread_,UINT64_MAX);threadFree(thread_);thread_=nullptr;}
    }
public:
    ~LauncherConnectionDial(){shutdown();}
    LauncherConnectionDial()=default;
    LauncherConnectionDial(const LauncherConnectionDial&)=delete;
    LauncherConnectionDial& operator=(const LauncherConnectionDial&)=delete;
    bool pending()const{return thread_&&phase_!=LauncherDialPhase::none;}
    void reap(){if(thread_&&phase_==LauncherDialPhase::none&&job_->done()){join();job_.reset();}}
    bool start(const Endpoint& endpoint,LauncherDialPhase phase){
        reap();if(thread_||phase==LauncherDialPhase::none)return false;
        if(++generation_==0)++generation_;
        job_.reset(new(std::nothrow) ConnectionDialJob(endpoint,generation_,3000));
        if(!job_)return false;
        phase_=phase;
        thread_=threadCreate([](void* context){static_cast<ConnectionDialJob*>(context)->run();},job_.get(),96*1024,0x33,0,false);
        if(!thread_){phase_=LauncherDialPhase::none;job_.reset();return false;}
        return true;
    }
    void cancel(){if(job_)job_->cancel();phase_=LauncherDialPhase::none;reap();}
    bool take(LauncherDialResult& out){
        if(!pending()||!job_->done())return false;
        join();out.phase=phase_;out.generation=generation_;out.job=std::move(job_);phase_=LauncherDialPhase::none;return true;
    }
    void shutdown(){cancel();join();job_.reset();}
};
}
#endif
