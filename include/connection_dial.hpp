#pragma once
#include "app_endpoint.hpp"
#include "mc_protocol.hpp"
#include <atomic>
#include <chrono>
namespace mc {
// Caller owns worker lifetime and must join it before destruction. Only DNS
// SRV resolution and TCP connection execute on the worker; no profile,
// authentication token, Protocol or gameplay state is present here.
class ConnectionDialJob {
public:
    ConnectionDialJob(Endpoint endpoint,uint64_t generation,int timeout_ms=3000,int adoption_timeout_ms=3000);
    ConnectionDialJob(const ConnectionDialJob&)=delete;
    ConnectionDialJob& operator=(const ConnectionDialJob&)=delete;
    void run();
    void cancel(){cancelled_.store(true,std::memory_order_release);}
    bool done()const{return done_.load(std::memory_order_acquire);}
    bool ready()const{return done()&&success_&&!cancelled_.load(std::memory_order_acquire)&&!consumed_&&std::chrono::steady_clock::now()<adoption_deadline_;}
    std::string error()const;
    bool matches(const Endpoint&,uint64_t generation)const;
private:
    friend class ClientSession;
    bool adopt(SocketSession&,const Endpoint&,uint64_t generation);
    Endpoint endpoint_,transport_;
    uint64_t generation_=0;
    int timeout_ms_=3000,adoption_timeout_ms_=3000;
    std::chrono::steady_clock::time_point adoption_deadline_{};
    SocketSession socket_;
    std::atomic<bool> started_{false},cancelled_{false},done_{false};
    bool success_=false,consumed_=false;
    std::string error_;
};
}
