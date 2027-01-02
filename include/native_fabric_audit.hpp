#pragma once
#include "native_compatibility_identity.hpp"
#include "native_mod_resource_archive.hpp"
namespace mc {
struct NativeFabricAuditEntry {
    std::string filename;
    NativeArtifactIdentity artifact;
    NativeFabricMetadata metadata;
    bool store_verified=false,metadata_valid=false,version_target_matches=false;
};
struct NativeFabricAudit {
    NativeCompatibilityIdentity identity;
    std::vector<NativeFabricAuditEntry> entries;
    unsigned disabled=0,unresolved=0,exact_conflicts=0,non_fabric=0;
    bool api_matches=false,identity_complete=false;
};
// Explicit owner-worker action. Never activates archives or validates a
// runtime by metadata alone. Unresolved expressions/nested dependencies need
// matching dev-runtime witness; no inferred Fabric semver semantics.
// Optional compiled worker visitor sees one exact fingerprinted archive while
// its bounded Minizip index is still alive. No UI/World/GPU or network calls.
using NativeFabricArchiveVisitor=bool(*)(void*,const NativeFabricAuditEntry&,NativeModResourceArchive&,ResourceProgress&);
bool audit_native_fabric_profile(const std::string& packages,const NativeFabricProfile&,uint32_t protocol,ResourceProgress&,NativeFabricAudit&,NativeFabricArchiveVisitor visitor=nullptr,void* context=nullptr);
void assess_native_fabric_requirements(const NativeFabricProfile&,NativeFabricAudit&);
}
