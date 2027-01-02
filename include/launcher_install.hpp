#pragma once
#include "resource_download.hpp"
#include "launcher_versions.hpp"
#include <atomic>
#include <array>
namespace mc {
enum class InstallPhase {idle,download,project_assets,version_metadata,optional_audio,complete,failed};
struct RuntimeAssetSelection {
    std::string root,vft_sha256;
    std::array<uint8_t,32> icon_digest{};
    bool managed=false,latest=false;
    uint32_t bound_states=0,unknown_states=0,icon_count=0,fact_tables=0,generation=0;
};
struct NativeCatalogProbe {
    RuntimeAssetSelection runtime;
    std::atomic<bool> done{true},cancel{false};
    void run(const std::string& version_root,const std::string& legacy_root);
};
struct NativeInstallJob {
    ResourceProgress progress;
    std::atomic<InstallPhase> phase{InstallPhase::idle};
    std::atomic<bool> done{true};
    uint32_t icon_count=0,bound_states=0,unknown_states=0,fact_tables=0;
    bool native_ready=false,optional_audio_ready=false,version_metadata_ready=false;
    CatalogVersion requested;
    RuntimeAssetSelection runtime;
    bool runtime_checked=false;
};
// Managed generations require exact validated receipts. Legacy roots are only
// candidate paths; native scene still validates individual tables/catalogs
// before use. This helper never writes, repairs or downloads anything.
RuntimeAssetSelection select_runtime_assets(const std::string& version_root,const std::string& legacy_root,const std::atomic<bool>* cancel=nullptr);
std::string runtime_visual_catalog(const std::string& root);
// Additional SD capacity before explicit installation: verified complete raw
// files need no duplicate storage, and a valid-sized partial may resume. The
// transfer still independently verifies the full hash and range response.
uint64_t native_install_required_bytes(const std::string& cache,const ResourceArtifact* artifacts,size_t count,bool generate);
uint64_t native_source_cache_bytes(const std::string& cache);
bool cleanup_native_source_cache(const std::string& cache,const std::string& version_root,bool confirmed);
#ifdef __3DS__
// Versions share verified download cache. The version directory only holds
// privately generated tables; original game data is never included in CIA.
void install_native_779(NativeInstallJob&,const char* ca,const char* cache,const char* version_root);
#endif
}
