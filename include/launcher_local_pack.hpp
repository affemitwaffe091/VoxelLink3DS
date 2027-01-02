#pragma once
#include "native_layered_assets.hpp"
#include "pack_sound_layers.hpp"
#include <atomic>
namespace mc {
constexpr size_t launcher_local_pack_limit=4;
constexpr uint64_t launcher_local_pack_byte_limit=32u*1024u*1024u;
// Instance-local derived assets are private; no copied game tables, credentials,
// or executable content. Ordered source archives remain the source of identity.
bool load_selected_local_projection(const std::vector<std::string>& archives,const std::string& version_root,const std::string& parent,NativeLayeredInstall&,const std::atomic<bool>* cancel=nullptr);
inline bool load_selected_local_projection(const std::string& archive,const std::string& version_root,const std::string& parent,NativeLayeredInstall& out){return load_selected_local_projection(std::vector<std::string>{archive},version_root,parent,out);}
struct LauncherLocalPackJob {
    ResourceProgress progress;
    std::vector<std::string> archives,filenames;
    std::string parent;
    unsigned instance=0;
    NativeLayeredInstall install;PackSoundLayerReport sounds;
    bool ok=false,sounds_ready=false;
    std::atomic<bool> done{true};
    void run();
};
}
