#pragma once
#include "resource_download.hpp"
#include "resource_pack_stack.hpp"
#include "native_resource_pack.hpp"
#include "official_audio.hpp"
#include <atomic>
namespace mc {
struct LauncherServerPackJob {
    ResourceProgress progress;
    PackState request;
    LocalResourcePack archive;
    TextureOverridePatch patch;
    ItemIconOverlay icons;
    PackSoundOverlay sounds;
    NativePackReport report;
    std::string path,base;
    NativePackCatalog generated_catalog;
    bool generated=false,projected=false;
    std::atomic<bool> done{false};
#ifdef __3DS__
    void run();
#endif
};
struct ServerPackLayer {
    PackTicket ticket;TextureOverridePatch patch;ItemIconOverlay icons;PackSoundOverlay sounds;
};
struct ServerPackMerge {
    TextureOverridePatch patch;ItemIconOverlay icons;PackSoundOverlay sounds;bool server_sound=false;
};
// Every layer is relative to the same immutable verified base. Caller owns
// GPU activation and protocol acknowledgements. Invalid or over-budget layers
// leave output untouched. Upper offers supersede only supplied entries.
bool combine_server_pack_layers(const TextureOverridePatch&,const ItemIconOverlay&,const PackSoundOverlay&,
                                const std::vector<ServerPackLayer>&,ServerPackMerge&);
}
