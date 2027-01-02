#pragma once
#include "native_layered_assets.hpp"
#include "resource_pack_stack.hpp"
namespace mc {
struct NativeServerModelLayer {PackState state;const LocalResourcePack* archive=nullptr;};
struct NativeServerModelPolicy {
    bool configuration_phase=false,no_authoritative_world=false;
    bool allow_uncached=false,explicit_offline_prepare=false;
    uint64_t remaining_ms=0; // verified caller budget; 0=unknown, cache-only in config
};
enum class NativeServerModelStatus:uint8_t {ready_for_owner,prepared_offline,unsafe_phase,invalid_stack,unsupported_content,cache_miss,deadline,cancelled,projection_failed};
struct NativeServerModelBinding {PackTicket ticket;std::string sha1,sha256;};
// Credential-free exact snapshot from the worker and current authoritative
// PackState. Caller need not retain the potentially large immutable ZIP bytes.
struct NativeServerModelCurrentLayer {PackState state;std::string verified_sha256;};
struct NativeServerModelCandidate {
    NativeLayeredInstall visuals;
    std::vector<std::string> ordered_local_sha256;
    std::vector<NativeServerModelBinding> ordered_server;
    uint64_t session_generation=0;
    bool direct_base=false,owner_ready=false;
};
// Initial strict full-model subset: compatible blockstate/model/block texture
// packs only, exact consumed-path audit and baseline coverage. No music, Java,
// networking, Scene/GPU mutation or ACK. Caller owns archive lifetime and must
// cancel on session/phase/deadline changes. Uncached work needs explicit
// offline preparation or a conservatively verified config deadline budget.
NativeServerModelStatus prepare_native_server_model(const std::string& jar,const std::string& version_root,const std::string& projection_parent,uint32_t protocol,const std::vector<const LocalResourcePack*>& local,const std::vector<NativeServerModelLayer>& server,uint64_t session_generation,const NativeServerModelPolicy&,ResourceProgress&,NativeServerModelCandidate&);
// Recheck actual authoritative ticket/digest order immediately before owner
// activation. Success is NOT permission to acknowledge before real GPU swap.
bool native_server_model_candidate_current(const NativeServerModelCandidate&,const std::vector<const LocalResourcePack*>& local,const std::vector<NativeServerModelLayer>& server,uint64_t session_generation);
bool native_server_model_candidate_current(const NativeServerModelCandidate&,const std::vector<std::string>& ordered_local_sha256,const std::vector<NativeServerModelCurrentLayer>& current_server,uint64_t session_generation);
}
