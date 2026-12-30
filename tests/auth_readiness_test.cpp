#include "auth_readiness.hpp"
#include <cassert>
#include <cstdio>
using namespace mc;
static AuthClockSample clock_at(int64_t epoch,uint64_t uptime){
    return {epoch,(static_cast<uint64_t>(epoch)+2208988800ULL)*1000ULL,uptime};
}
int main(){
    AuthReadiness r;auto t=clock_at(1798761600,120000);
    assert(!r.prepare(t,false));assert(!r.confirm(t,true));r.service(t);
    assert(r.snapshot().state==AuthReadinessState::idle);
    assert(r.prepare(t,true));assert(!r.confirm(t,false));r.service(t);
    assert(r.snapshot().state==AuthReadinessState::confirm_utc);
    assert(!r.confirm(clock_at(t.unix_seconds+3600,120001),true));
    assert(r.snapshot().result.status==AuthMetadataStatus::clock_invalid);
    assert(r.prepare(t,true));assert(!r.confirm(clock_at(t.unix_seconds+31,151000),true));
    assert(r.prepare(t,true));assert(r.confirm(t,true));
    r.cancel();r.service(t);assert(r.snapshot().state==AuthReadinessState::cancelled);
    assert(r.prepare(t,true));assert(r.confirm(t,true));r.service(clock_at(t.unix_seconds+30,151000));
    assert(r.snapshot().result.status==AuthMetadataStatus::clock_invalid);
    assert(r.prepare(t,true));assert(r.confirm(t,true));r.service(t);
    assert(r.snapshot().state==AuthReadinessState::complete);
    // Default host build cannot contact the public endpoint. Missing reviewed
    // immutable ROMFS file fails before any networking.
    assert(r.snapshot().result.status==AuthMetadataStatus::invalid_trust_store);
    assert(!r.confirm(t,true));
    std::puts("Auth readiness PASS: two local actions, clock drift/expiry, cancel, trust gate");
}
