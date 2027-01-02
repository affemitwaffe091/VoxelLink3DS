#include "auth.hpp"
#include <cassert>
#include <cstring>
#include <deque>
#include <iostream>
#include <vector>

using namespace mc;
namespace {
constexpr char fixture_id[] = "f1c71000-dead-beef-ffff-000000000001";
template<size_t N> void set(std::array<char,N>& s, const char* text) {
    assert(std::strlen(text) < N);
    s = {};
    std::memcpy(s.data(), text, std::strlen(text));
}
AuthConfig configuration(bool refresh = false) {
    AuthConfig c;
    set(c.client_id, fixture_id);
    c.allow_refresh = refresh;
    return c;
}
AuthReply success() { AuthReply r; r.code = AuthReplyCode::ok; r.security = AuthSecurity::verified_https; return r; }
AuthReply response(AuthReplyCode code) { auto r = success(); r.code = code; return r; }
AuthReply device(uint32_t interval = 5, uint32_t expires = 30) {
    auto r = success();
    set(r.user_code, "TEST-123"); // Fake fixture, no real device code.
    r.interval_s = interval; r.expires_in_s = expires;
    return r;
}
AuthReply token(uint32_t expires = 60) { auto r = success(); r.expires_in_s = expires; return r; }
AuthReply owned() { auto r = success(); r.owns_java = true; return r; }
AuthReply profile() {
    auto r = success();
    set(r.profile.uuid, "00000000000000000000000000000001");
    set(r.profile.name, "FixtureUser");
    return r;
}
struct FakeTransport final : AuthTransport {
    bool allow = true;
    bool saved=false;bool has_saved_account()const override{return saved;}
    std::deque<std::pair<AuthStep, AuthReply>> queue;
    std::vector<AuthStep> calls;
    unsigned discards = 0;
    uint64_t generation = 0;
    AuthSessionDigest last_digest_format = AuthSessionDigest::legacy_signed_hex;
    bool approved_registration(std::string_view id) const override { return allow && id == fixture_id; }
    AuthReply exchange(const AuthRequest& request) override {
        assert(request.client_id == fixture_id);
        assert(request.generation > 0);
        if (!generation) generation = request.generation;
        assert(generation == request.generation);
        assert(!queue.empty());
        auto reply = queue.front(); queue.pop_front();
        assert(reply.first == request.step);
        assert((request.step == AuthStep::session_join) == !request.server_hash.empty());
        calls.push_back(request.step);
        if (request.step == AuthStep::session_join) last_digest_format = request.digest_format;
        return reply.second;
    }
    void discard(uint64_t g) noexcept override {
        assert(g != 0 && (generation == 0 || g == generation));
        generation = 0;
        ++discards;
    }
    void push(AuthStep s, AuthReply r) { queue.emplace_back(s, r); }
    void after_microsoft(AuthReply entitlement = owned(), AuthReply selected = profile()) {
        push(AuthStep::xbox_user, success());
        push(AuthStep::xbox_service, success());
        push(AuthStep::minecraft_token, token());
        push(AuthStep::ownership, entitlement);
        if (entitlement.owns_java) push(AuthStep::profile, selected);
    }
};
void ready(AuthFlow& flow, FakeTransport& t, uint64_t base = 100, bool refresh = false) {
    t.push(AuthStep::device_start, device());
    t.push(AuthStep::device_poll, success());
    t.after_microsoft();
    assert(flow.begin(configuration(refresh), base, true));
    assert(flow.tick(base) == AuthStatus::waiting_for_browser);
    assert(flow.tick(base+4) == AuthStatus::waiting_for_browser);
    assert(t.calls.size() == 1);
    assert(flow.tick(base+5) == AuthStatus::exchanging_xbox);
    assert(!flow.prompt());
    for (unsigned i = 0; i < 5; ++i) flow.tick(base+5);
    assert(flow.status() == AuthStatus::ready && flow.profile());
    assert(t.queue.empty());
}
} // namespace

int main() {
    {
        FakeTransport t; AuthFlow f(t); t.saved=true;
        t.push(AuthStep::microsoft_refresh,success());t.after_microsoft();
        assert(f.begin(configuration(true),100,true)&&f.status()==AuthStatus::refreshing);
        for(unsigned i=0;i<6;++i)f.tick(100);
        assert(f.profile()&&t.queue.empty()&&!f.prompt());
    }
    { // Production remains disabled; no requests with no config or consent.
        UnavailableAuthTransport t;
        AuthFlow f(t);
        assert(!f.begin(configuration(), 0, true));
        assert(f.error() == AuthError::provider_required);
        assert(!f.begin({}, 0, true));
        assert(f.error() == AuthError::invalid_registration);
        assert(!f.begin(configuration(), 0, false));
        assert(f.error() == AuthError::user_action_required);
    }
    {
        FakeTransport t; AuthFlow f(t);
        t.push(AuthStep::device_start, device(7, 100));
        assert(f.begin(configuration(), 10, true));
        assert(t.calls.empty());
        f.tick(10);
        assert(f.prompt() && f.prompt()->deadline_s == 110 && f.next_action_s() == 17);
        assert(f.authorize_session("abc", 11, true) == AuthJoin::not_ready);
        f.tick(16);
        assert(t.calls.size() == 1);
        t.push(AuthStep::device_poll, response(AuthReplyCode::pending));
        f.tick(17); assert(f.next_action_s() == 24);
        t.push(AuthStep::device_poll, response(AuthReplyCode::slow_down));
        f.tick(24); assert(f.next_action_s() == 36);
        t.push(AuthStep::device_poll, response(AuthReplyCode::declined));
        f.tick(36);
        assert(f.error() == AuthError::authorization_declined && !f.prompt() && !f.profile());
        assert(t.discards == 1);
        f.tick(100); assert(t.calls.size() == 4);
    }
    {
        FakeTransport t; AuthFlow f(t); ready(f,t);
        assert(std::string_view(f.profile()->name.data()) == "FixtureUser");
        assert(f.authorize_session("abcd", 106, false) == AuthJoin::invalid_request);
        assert(f.authorize_session("not_a_hash", 106, true) == AuthJoin::invalid_request);
        t.push(AuthStep::session_join, success());
        assert(f.authorize_session("-f01a", 106, true) == AuthJoin::accepted);
        assert(f.authorize_session("abcd", 107, true) == AuthJoin::wait);
        assert(f.authorize_session("abcd", 108, true, AuthSessionDigest::protocol779_base32hex) == AuthJoin::invalid_request);
        assert(f.authorize_session("0123456789ABCDEFGHIJKLMNOPQRSTUV0123456w", 108, true, AuthSessionDigest::protocol779_base32hex) == AuthJoin::invalid_request);
        t.push(AuthStep::session_join, success());
        assert(f.authorize_session("0123456789ABCDEFGHIJKLMNOPQRSTUV01234567", 108, true, AuthSessionDigest::protocol779_base32hex) == AuthJoin::accepted);
        assert(t.last_digest_format == AuthSessionDigest::protocol779_base32hex);
        f.cancel();
        assert(!f.profile() && t.discards == 1 && f.status() == AuthStatus::cancelled);
        assert(f.authorize_session("abcd", 110, true) == AuthJoin::not_ready);
    }
    {
        FakeTransport t; AuthFlow f(t); t.push(AuthStep::device_start, device(5, 6));
        assert(f.begin(configuration(), 100, true)); f.tick(100); f.tick(106);
        assert(f.error() == AuthError::expired && t.calls.size() == 1 && t.discards == 1);
    }
    {
        FakeTransport t; AuthFlow f(t); auto invalid = device(); invalid.user_code.fill('A');
        t.push(AuthStep::device_start, invalid);
        assert(f.begin(configuration(), 100, true)); f.tick(100);
        assert(f.error() == AuthError::invalid_response && t.discards == 1);
    }
    {
        FakeTransport t; AuthFlow f(t); auto bad_tls = device(); bad_tls.security = AuthSecurity::rejected;
        t.push(AuthStep::device_start, bad_tls);
        assert(f.begin(configuration(), 100, true)); f.tick(100);
        assert(f.error() == AuthError::tls_rejected && t.discards == 1);
    }
    {
        FakeTransport t; AuthFlow f(t); t.push(AuthStep::device_start, device());
        t.push(AuthStep::device_poll, success());
        t.after_microsoft(success()); // Ownership explicitly false.
        assert(f.begin(configuration(), 100, true)); f.tick(100);
        for (int i=0;i<5;++i) f.tick(105);
        assert(f.error() == AuthError::not_owned && !f.profile());
    }
    {
        FakeTransport t; AuthFlow f(t); ready(f,t);
        f.tick(165); assert(f.error() == AuthError::expired && t.discards == 1);
    }
    {
        FakeTransport t; AuthFlow f(t); ready(f,t,100,true);
        t.push(AuthStep::microsoft_refresh, success());
        t.after_microsoft();
        assert(f.tick(165) == AuthStatus::exchanging_xbox);
        assert(!f.profile());
        for (unsigned i=0; i<5; ++i) f.tick(165);
        assert(f.profile() && t.queue.empty());
        f.cancel(); assert(t.discards == 1);
    }
    {
        FakeTransport t; AuthFlow f(t); ready(f,t,100,true);
        auto different = profile(); different.profile.uuid[31] = '2';
        t.push(AuthStep::microsoft_refresh, success());
        t.after_microsoft(owned(), different);
        f.tick(165); for(unsigned i=0;i<5;++i) f.tick(165);
        assert(f.error() == AuthError::invalid_response && t.discards == 1);
    }
    {
        FakeTransport t; AuthFlow f(t); t.push(AuthStep::device_start, device());
        assert(f.begin(configuration(), 100, true)); f.tick(100); f.tick(99);
        assert(f.error() == AuthError::clock_error && t.discards == 1);
    }
    {
        FakeTransport t; AuthFlow f(t); auto temp = response(AuthReplyCode::temporary);
        temp.security = AuthSecurity::no_connection;
        for (unsigned i = 0; i < 6; ++i) t.push(AuthStep::device_start, temp);
        assert(f.begin(configuration(), 100, true));
        for(unsigned i=0; i<6; ++i) f.tick(f.next_action_s());
        assert(f.error() == AuthError::network_unavailable && t.discards == 1);
    }
    {
        FakeTransport t; AuthFlow f(t);
        AuthConfig c=configuration(); c.goal=AuthGoal::microsoft_identity_only;
        t.push(AuthStep::device_start, device());
        t.push(AuthStep::device_poll, success());
        assert(f.begin(c,100,true)); f.tick(100); f.tick(105);
        assert(f.status()==AuthStatus::identity_verified && !f.profile() && !f.prompt());
        assert(t.discards==1 && t.calls.size()==2 && t.queue.empty());
        assert(f.authorize_session("abcd",106,true)==AuthJoin::not_ready);
    }
    {
        FakeTransport t; AuthFlow f(t); ready(f,t);
        assert(f.authorize_session("abcd",165,true)==AuthJoin::not_ready);
        assert(f.error()==AuthError::expired && !f.profile() && t.discards==1);
        assert(t.calls.size()==7);
        f.cancel(); assert(t.discards==1);
    }
    {
        FakeTransport t; AuthFlow f(t); ready(f,t,100,true);
        assert(f.authorize_session("abcd",165,true)==AuthJoin::not_ready);
        assert(f.status()==AuthStatus::refreshing && !f.profile());
        assert(t.calls.size()==7 && !t.discards);
        f.cancel(); assert(t.discards==1);
        f.tick(166); assert(t.calls.size()==7);
    }
    {
        FakeTransport t; AuthFlow f(t);
        t.push(AuthStep::device_start,device());
        t.push(AuthStep::device_poll,success());
        t.push(AuthStep::xbox_user,success());
        t.push(AuthStep::xbox_service,success());
        t.push(AuthStep::minecraft_token,token(1));
        assert(f.begin(configuration(),100,true));
        f.tick(100);
        for(unsigned i=0;i<4;++i)f.tick(105);
        assert(f.status()==AuthStatus::verifying_ownership);
        f.tick(106);
        assert(f.error()==AuthError::expired && t.discards==1 && t.calls.size()==5);
    }
    {
        FakeTransport t; AuthFlow f(t); ready(f,t);
        t.push(AuthStep::session_join,response(AuthReplyCode::declined));
        assert(f.authorize_session("abcd",106,true)==AuthJoin::refused);
        assert(f.error()==AuthError::authorization_declined && !f.profile() && t.discards==1);
    }
    {
        FakeTransport t; AuthFlow f(t); ready(f,t,100,true);
        t.push(AuthStep::microsoft_refresh,response(AuthReplyCode::declined));
        f.tick(165); assert(f.error()==AuthError::authorization_declined && t.discards==1);
        assert(!f.profile());f.tick(170);assert(t.calls.size()==8);
    }
    std::cout << "Auth lifecycle fixtures: PASS (no real service, credential, or network traffic)\n";
}
