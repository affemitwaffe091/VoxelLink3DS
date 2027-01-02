#pragma once
#include "native_fabric_audit.hpp"
#include "native_fact_install.hpp"
#include <memory>
namespace mc {
// Worker output is only exact prepared inert facts. It has no Protocol,
// actor/World, GPU or provider pointer; runtime owner must still independently
// qualify actual module behavior, negotiated registry remap, and version.
struct NativeFabricPrepared {
    NativeFabricProfile profile;
    NativeFabricAudit audit;
    NativeFactReceipt expected;
    std::unique_ptr<NativeGameplayFacts> facts;
    unsigned instance=0;uint64_t instance_generation=0;
    bool ready()const{return facts&&facts->receipt_verified()&&audit.identity_complete&&expected.identity==audit.identity&&facts->compatible(audit.identity,expected.source_sha256)&&expected.identity.matches_profile(profile);}
    bool matches_selection(unsigned slot,uint64_t generation,const NativeFabricProfile& current)const{return ready()&&instance==slot&&instance_generation==generation&&profile==current;}
};
using NativeFabricPrepareVisitor=bool(*)(void*,const NativeGameplayFacts&,const NativeFabricAuditEntry&,NativeModResourceArchive&,ResourceProgress&);
struct NativeFabricPreparationJob {
    ResourceProgress progress;
    NativeFabricProfile profile;
    NativeFactReceipt expected; // independently reviewed, not sourced from incoming server
    std::string packages,managed_fact_root;
    size_t resident_budget=native_fact_resident_cap;
    // Worker-private prepared output owner supplied by compiled caller, kept
    // alive until join; callback may build data-only visuals from current index.
    NativeFabricPrepareVisitor visit_archive=nullptr;void* visitor_context=nullptr;
    void(*discard_prepared_assets)(void*)=nullptr; // worker-private transactional cleanup
    unsigned instance=0;uint64_t instance_generation=0;
    NativeFabricPrepared prepared;
    std::atomic<bool> done{true};
    void run();
};
}
