#include "auth_worker.hpp"
#include <cassert>
#include <condition_variable>
#include <cstring>
#include <chrono>
#include <thread>
#include <cstdio>
using namespace mc;
struct BlockingFixture final:AuthTransport {
    std::mutex mutex;
    std::condition_variable cv;
    bool entered=false,release=false;
    unsigned requests=0,discards=0;
    bool approved_registration(std::string_view)const override{return true;}
    AuthReply exchange(const AuthRequest& request)override{
        assert(request.step==AuthStep::device_start);
        std::unique_lock<std::mutex> lock(mutex);
        ++requests;entered=true;cv.notify_all();
        assert(cv.wait_for(lock,std::chrono::seconds(2),[&]{return release;}));
        AuthReply reply;reply.code=AuthReplyCode::ok;reply.security=AuthSecurity::verified_https;
        std::memcpy(reply.user_code.data(),"TEST-123",8);
        reply.expires_in_s=100;reply.interval_s=5;return reply;
    }
    void discard(uint64_t)noexcept override{++discards;}
};
int main(){
    AuthConfig config{};std::memcpy(config.client_id.data(),"f1c71000-dead-beef-ffff-000000000001",36);
    config.goal=AuthGoal::microsoft_identity_only;
    BlockingFixture provider;
    AuthWorker worker(provider);
    worker.configure(config,true,false);
    assert(worker.snapshot().view().sign_in_enabled);
    assert(!worker.submit(AuthPanelAction::sign_in,false));
    assert(worker.submit(AuthPanelAction::sign_in,true));
    assert(!worker.submit(AuthPanelAction::sign_in,true));
    std::thread t([&]{worker.service(100);});
    {
        std::unique_lock<std::mutex> lock(provider.mutex);
        assert(provider.cv.wait_for(lock,std::chrono::seconds(2),[&]{return provider.entered;}));
        assert(worker.snapshot().busy);
        assert(worker.submit(AuthPanelAction::cancel,true));
        assert(worker.snapshot().status==AuthStatus::cancelled && !worker.snapshot().has_prompt);
        provider.release=true;provider.cv.notify_all();
    }
    t.join();
    assert(provider.requests==1&&provider.discards==1);
    assert(worker.snapshot().status==AuthStatus::cancelled && !worker.snapshot().has_prompt);
    worker.service(105);assert(provider.requests==1);
    assert(worker.submit(AuthPanelAction::tls_probe,true));worker.service(106);
    assert(worker.take_tls_request()&&!worker.take_tls_request());
    assert(worker.submit(AuthPanelAction::sign_in,true));
    assert(worker.submit(AuthPanelAction::cancel,true));
    worker.service(107);assert(provider.requests==1);
    worker.stop();worker.service(108);assert(worker.stopped());
    assert(!worker.submit(AuthPanelAction::sign_in,true));
    std::puts("Auth worker PASS: bounded mailbox, concurrent cancel hides stale code, stop drains");
}
