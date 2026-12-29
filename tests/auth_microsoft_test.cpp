#include "auth_microsoft.hpp"
#include <cassert>
#include <cstdlib>
#include <cstring>
#include <cstdio>
#ifdef VOXELLINK_MS_LOCAL_FIXTURE
#include <curl/curl.h>
#endif
using namespace mc;
int main(int argc,char** argv){
    AuthConfig config{};
    std::memcpy(config.client_id.data(),"f1c71000-dead-beef-ffff-000000000001",36);
    config.goal=AuthGoal::microsoft_identity_only;
#ifdef VOXELLINK_MS_LOCAL_FIXTURE
    assert(argc==4);
    assert(curl_global_init(CURL_GLOBAL_DEFAULT)==CURLE_OK);
    auto port=uint16_t(std::strtoul(argv[2],nullptr,10));
    {
        MicrosoftIdentityTransport provider(argv[1],false,1798560000LL);
        provider.local_fixture_port(port);
        AuthFlow f(provider);
        assert(!f.begin(config,100,true) && f.error()==AuthError::provider_required);
    }
    {
        MicrosoftIdentityTransport provider(argv[3],true,1798560000LL);
        provider.local_fixture_port(port);
        AuthFlow f(provider);
        assert(f.begin(config,100,true));
        f.tick(100);assert(f.error()==AuthError::tls_rejected);
    }
    {
        MicrosoftIdentityTransport provider(argv[1],true,1798560000LL);
        provider.local_fixture_port(port);
        AuthFlow f(provider);
        assert(f.begin(config,100,true));
        assert(f.tick(100)==AuthStatus::waiting_for_browser);
        assert(f.tick(104)==AuthStatus::waiting_for_browser);
        assert(f.tick(105)==AuthStatus::waiting_for_browser && f.next_action_s()==110);
        assert(f.tick(110)==AuthStatus::waiting_for_browser && f.next_action_s()==120);
        assert(f.tick(120)==AuthStatus::identity_verified);
        assert(!f.profile()&&!f.prompt());
        assert(f.authorize_session("abcd",121,true)==AuthJoin::not_ready);
    }
    curl_global_cleanup();
    std::puts("Microsoft-only fixture: PASS (one device request, three polls; no tokens exported, no game services)");
#else
    (void)argc;(void)argv;
    MicrosoftIdentityTransport provider("ca.pem",true,1798560000LL);
    AuthFlow f(provider);
    assert(!f.begin(config,100,true));
    std::puts("Unprovisioned Microsoft provider: PASS");
#endif
}
