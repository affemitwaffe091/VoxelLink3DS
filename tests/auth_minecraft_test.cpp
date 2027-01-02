#include "auth_minecraft.hpp"
#include "online_join779.hpp"
#include <cassert>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#ifdef VOXELLINK_MC_LOCAL_FIXTURE
#include <curl/curl.h>
#endif
using namespace mc;
int main(int argc,char** argv){
 AuthConfig c{};std::memcpy(c.client_id.data(),"f1c71000-dead-beef-ffff-000000000001",36);c.allow_refresh=true;
#ifdef VOXELLINK_MC_LOCAL_FIXTURE
 assert((argc==4||argc==5)&&curl_global_init(CURL_GLOBAL_DEFAULT)==CURLE_OK);auto port=uint16_t(std::strtoul(argv[2],nullptr,10));
 if(argc==5){
    MinecraftAuthTransport p(argv[1],true,1798560000LL);p.local_fixture_port(port);AuthFlow f(p);
    assert(f.begin(c,100,true));assert(f.tick(100)==AuthStatus::waiting_for_browser);
    f.tick(105);f.tick(110);f.tick(120);f.tick(121);f.tick(122);
    if(std::string_view(argv[4])=="xsts"){assert(f.status()==AuthStatus::failed&&f.last_step()==AuthStep::xbox_service&&f.last_http_status()==401&&f.last_detail()==AuthDetail::xbox_account_restricted);}
    else if(std::string_view(argv[4])=="xsts_unknown"){assert(f.status()==AuthStatus::failed&&f.last_step()==AuthStep::xbox_service&&f.last_http_status()==401&&f.last_detail()==AuthDetail::http_status);}
    else {
        f.tick(123);const std::string_view kind=argv[4];
        const auto detail=kind=="registration"||kind=="registration_full"||kind=="registration_problem"?AuthDetail::minecraft_app_registration_invalid:
            kind=="html"||kind=="html_success"?AuthDetail::non_json_response:
            kind=="bad_json"?AuthDetail::invalid_json:AuthDetail::minecraft_exchange_forbidden;
        assert(f.status()==AuthStatus::failed&&f.last_step()==AuthStep::minecraft_token&&f.last_http_status()==(kind=="html_success"?200:403)&&f.last_detail()==detail);
    }
    assert(f.error()==(std::string_view(argv[4])=="html_success"?AuthError::invalid_response:AuthError::account_restricted)&&!f.profile()&&!f.prompt());curl_global_cleanup();return 0;
 }
 {MinecraftAuthTransport bad(argv[1],false,1798560000LL);bad.local_fixture_port(port);AuthFlow f(bad);assert(!f.begin(c,100,true));}
 {MinecraftAuthTransport bad(argv[3],true,1798560000LL);bad.local_fixture_port(port);AuthFlow f(bad);assert(f.begin(c,100,true));f.tick(100);assert(f.error()==AuthError::tls_rejected);}
 for(unsigned expected:{700016u,0u}){MinecraftAuthTransport p(argv[1],true,1798560000LL);p.local_fixture_port(port);AuthFlow f(p);assert(f.begin(c,100,true));f.tick(100);assert(f.error()==AuthError::provider_required&&f.last_http_status()==401&&f.last_aadsts_code()==expected&&!f.prompt());}
 {MinecraftAuthTransport p(argv[1],true,1798560000LL);p.local_fixture_port(port);AuthFlow f(p);assert(f.begin(c,100,true));f.tick(100);assert(f.error()==AuthError::invalid_response&&!f.prompt());}
 {MinecraftAuthTransport p(argv[1],true,1798560000LL);p.local_fixture_port(port);AuthFlow f(p);assert(!f.begin(c,100,false));assert(f.begin(c,100,true));
  assert(f.tick(100)==AuthStatus::waiting_for_browser&&f.prompt()&&std::string_view(f.prompt()->display_uri())=="https://www.microsoft.com/link"&&f.prompt()->deadline_s==1000);assert(f.tick(104)==AuthStatus::waiting_for_browser);assert(f.tick(105)==AuthStatus::waiting_for_browser);assert(f.tick(110)==AuthStatus::waiting_for_browser&&f.next_action_s()==120);
  assert(f.tick(120)==AuthStatus::exchanging_xbox);assert(f.tick(121)==AuthStatus::exchanging_xbox);assert(f.tick(122)==AuthStatus::exchanging_service);assert(f.tick(123)==AuthStatus::verifying_ownership);assert(f.tick(124)==AuthStatus::loading_profile);assert(f.tick(125)==AuthStatus::loading_profile&&!f.profile());assert(f.tick(126)==AuthStatus::ready&&f.profile());
  assert(f.authorize_session("0123456789ABCDEFGHIJKLMNOPQRSTUV01234567",127,false,AuthSessionDigest::protocol779_base32hex)==AuthJoin::invalid_request);
  assert(f.authorize_session("0123456789ABCDEFGHIJKLMNOPQRSTUV01234567",127,true,AuthSessionDigest::protocol779_base32hex)==AuthJoin::accepted);OnlineChatCertificate779 first{};assert(f.public_chat_certificate(first)&&first.public_key_der.size()>200&&first.signature.size()==256);
  assert(f.tick(183)==AuthStatus::exchanging_xbox);assert(f.tick(184)==AuthStatus::exchanging_xbox);assert(f.tick(185)==AuthStatus::exchanging_service);assert(f.tick(186)==AuthStatus::verifying_ownership);assert(f.tick(187)==AuthStatus::loading_profile);assert(f.tick(188)==AuthStatus::loading_profile);assert(f.tick(189)==AuthStatus::ready);
  assert(f.authorize_session("0123456789ABCDEFGHIJKLMNOPQRSTUV01234567",190,true,AuthSessionDigest::protocol779_base32hex)==AuthJoin::accepted);
  OnlineChatCertificate779 second{};assert(f.public_chat_certificate(second)&&second.session_uuid!=first.session_uuid);
  f.cancel();assert(!f.public_chat_certificate(second)&&!f.profile()&&f.status()==AuthStatus::cancelled&&f.authorize_session("abc",191,true)==AuthJoin::not_ready);
 }
 curl_global_cleanup();std::puts("Bounded approved-provider synthetic TLS device/user/XSTS/game/ownership/profile/join/refresh/logout PASS");
#else
 (void)argc;(void)argv;MinecraftAuthTransport p("ca.pem",true,1798560000LL);AuthFlow f(p);assert(!f.begin(c,100,true));std::puts("Disabled default provider PASS");
#endif
}
