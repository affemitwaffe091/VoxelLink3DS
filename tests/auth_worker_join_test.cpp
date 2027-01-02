#include "auth_worker.hpp"
#include <cassert>
#include <cstring>
#include <condition_variable>
#include <thread>
#include <cstdio>
using namespace mc;
struct Fixture final:AuthTransport{
 std::mutex m;std::condition_variable cv;bool block=false,entered=false,release=false,temporary=false;unsigned joins=0,discarded=0;
 bool approved_registration(std::string_view)const override{return true;}
 bool requires_profile_certificate()const override{return true;}
 bool public_chat_certificate(OnlineChatCertificate779& cert)const override{cert.session_uuid[0]=1;cert.expires_at_ms=2000000000000;cert.public_key_der={1,2};cert.signature={3,4};return true;}
 AuthReply exchange(const AuthRequest&r)override{AuthReply out;out.security=AuthSecurity::verified_https;out.code=AuthReplyCode::ok;
  switch(r.step){case AuthStep::device_start:std::memcpy(out.user_code.data(),"TEST-123",8);out.interval_s=5;out.expires_in_s=100;break;
   case AuthStep::minecraft_token:out.expires_in_s=300;break;case AuthStep::ownership:out.owns_java=true;break;
   case AuthStep::profile:std::memcpy(out.profile.uuid.data(),"123456781234123412341234567890ab",32);std::memcpy(out.profile.name.data(),"NeutralFixture",14);break;
   case AuthStep::profile_certificate:out.expires_in_s=300;break;
   case AuthStep::session_join:{++joins;if(temporary){out.code=AuthReplyCode::temporary;out.http_status=503;out.detail=AuthDetail::http_status;}std::unique_lock<std::mutex> l(m);if(block){entered=true;cv.notify_all();cv.wait(l,[&]{return release;});}break;}
   default:break;}return out;
 }
 void discard(uint64_t)noexcept override{++discarded;}
};
int main(){Fixture f;AuthWorker w(f);AuthConfig c{};std::memcpy(c.client_id.data(),"f1c71000-dead-beef-ffff-000000000001",36);w.configure(c,true,true);
 auto sign=[&](uint64_t t){assert(w.submit(AuthPanelAction::sign_in,true));w.service(t);for(uint64_t i=t+5;i<t+14;++i)w.service(i);assert(w.snapshot().status==AuthStatus::ready);};
 sign(100);AuthProfile p{};uint64_t epoch=0,ticket=0;assert(w.online_profile(p,epoch));const auto old_epoch=epoch;
 const char* digest="0123456789ABCDEFGHIJKLMNOPQRSTUV01234567";
 assert(!w.request_session_join(p,epoch,digest,ticket,false));assert(!w.request_session_join(p,epoch,"bad",ticket,true));
 assert(w.request_session_join(p,epoch,digest,ticket,true)&&w.session_join_result(ticket)==AuthJoinReceipt::pending);assert(w.online_profile(p,epoch));w.service(115);assert(w.session_join_result(ticket)==AuthJoinReceipt::accepted);
 OnlineChatCertificate779 cert{};assert(w.online_chat_certificate(epoch,cert));w.cancel_session_join(ticket);assert(!w.online_chat_certificate(epoch,cert)&&w.session_join_result(ticket)==AuthJoinReceipt::refused);
 assert(w.request_session_join(p,epoch,digest,ticket,true));{std::lock_guard<std::mutex> lock(f.m);f.block=true;}
 std::thread background([&]{w.service(118);});{std::unique_lock<std::mutex> l(f.m);assert(f.cv.wait_for(l,std::chrono::seconds(2),[&]{return f.entered;}));assert(w.online_profile(p,epoch));assert(w.session_join_result(ticket)==AuthJoinReceipt::pending);assert(w.submit(AuthPanelAction::sign_out,true));assert(w.session_join_result(ticket)==AuthJoinReceipt::refused);f.release=true;}
 f.cv.notify_all();background.join();assert(!w.online_profile(p,epoch)&&!w.online_chat_certificate(old_epoch,cert));
 sign(130);assert(w.online_profile(p,epoch)&&epoch!=old_epoch);assert(!w.request_session_join(p,old_epoch,digest,ticket,true));
 f.block=false;f.temporary=true;assert(w.request_session_join(p,epoch,digest,ticket,true));w.service(145);assert(w.session_join_result(ticket)==AuthJoinReceipt::refused);
 auto d=w.session_join_diagnostic(ticket);assert(d.dispatched&&d.reason==AuthJoin::wait&&d.http==503&&w.online_profile(p,epoch));
 w.cancel_session_join(ticket);assert(!w.session_join_diagnostic(ticket).dispatched);
 assert(w.request_session_join(p,epoch,digest,ticket,true));w.service(146);d=w.session_join_diagnostic(ticket);assert(d.dispatched&&d.reason==AuthJoin::wait&&d.http==0);
 w.stop();w.service(150);assert(w.stopped());
 std::puts("Epoch/profile-bound asynchronous join, stale generation, public certificate, logout race and no unsolicited joins PASS");
}
