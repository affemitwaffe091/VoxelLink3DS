#pragma once
#include <atomic>
#include <cstdint>
#include <cstddef>
#include <string>
#include "resource_pack_local.hpp"
namespace mc {
struct ResourceArtifact {const char* name;const char* url;const char* sha1;uint32_t size;const char* sha512=nullptr;};
// Official 26.4.1 metadata independently resolved and hash checked.
extern const ResourceArtifact official_resources[3];
constexpr size_t official_effect_count=0
#define MC_SOUND(id,event,path,file,hash,url,size) +1
#include "official_sound_catalog.inc"
#undef MC_SOUND
;
extern const ResourceArtifact official_effects[official_effect_count];
extern const char* const official_effect_names[official_effect_count];
extern const char* const official_effect_paths[official_effect_count];
constexpr uint32_t resource_total_bytes=48274u+626816u+42629497u
#define MC_SOUND(id,event,path,file,hash,url,size) +size
#include "official_sound_catalog.inc"
#undef MC_SOUND
;
enum class ResourceState:unsigned {idle,working,complete,cancelled,failed};
enum class ResourceError:unsigned {none,filesystem,existing_invalid,network,integrity,trust,storage,range};
struct ResourceProgress {
    std::atomic<ResourceState> state{ResourceState::idle};
    std::atomic<ResourceError> error{ResourceError::none};
    std::atomic<uint32_t> bytes{0},total{0};
    std::atomic<bool> cancel{false};
    // Set only by explicit Install/Repair action for official files.
    bool repair_invalid=false;
};
bool verify_resource_file(const std::string&,const ResourceArtifact&);
bool verify_resource_file(const std::string&,const ResourceArtifact&,const std::atomic<bool>* cancel);
// Exact local fingerprint, one bounded read, no trust/authorization implication.
bool fingerprint_resource_file(const std::string&,uint32_t cap,uint32_t& bytes,std::string& sha1,std::string& sha512,const std::atomic<bool>* cancel=nullptr);
const char* resource_error_text(ResourceError);
#if defined(__3DS__) || defined(VOXELLINK_RESOURCE_CURL)
// Caller owns global curl and SOC lifecycle. No credentials sent.
void download_official_resources(ResourceProgress&,const char* ca,const char* root);
// Internal validated CDN callers only. Artifact owns stable strings.
void download_verified_artifact(ResourceProgress&,const char* ca,const char* root,const ResourceArtifact&);
void download_verified_artifacts(ResourceProgress&,const char* ca,const char* root,const ResourceArtifact*,size_t count);
// Composite worker stages may retain the working state until the final phase.
bool download_verified_artifacts_stage(ResourceProgress&,const char* ca,const char* root,const ResourceArtifact*,size_t count,bool finalize);
void download_server_pack(ResourceProgress&,const char* ca,const char* root,const ResourcePackOffer&,LocalResourcePack&,std::string& path);
#endif
}
