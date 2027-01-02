#pragma once
#include "official_audio.hpp"
#include "sound_effect_catalog.hpp"
namespace mc {
struct PackSoundLayerReport {unsigned applied=0,unsupported=0,layers=0;uint64_t pcm_bytes=0;};
// Ordered exact stack identity and SHA256 payload digest are checked before
// any decoded PCM is activated. This is local integrity, not proof of license.
bool encode_local_pack_sounds(const std::string& stack_sha256,const PackSoundOverlay&,PackSoundLayerReport&,std::vector<uint8_t>&);
bool decode_local_pack_sounds(const std::string& stack_sha256,const std::vector<uint8_t>&,PackSoundOverlay&,PackSoundLayerReport&);
bool load_local_pack_sounds(const std::string& visual_root,const std::string& stack_sha256,PackSoundOverlay&,PackSoundLayerReport&);
// Server layer replaces only supplied supported events; removal restores base.
PackSoundOverlay merge_pack_sound_layers(const PackSoundOverlay& local,const PackSoundOverlay& server);
#ifdef __3DS__
// Explicit local pack worker action. No network, no music, only direct single short-effect replacement
// definitions (weighted/alias/append forms explicitly unsupported). All selected packs must already be verified and authorized.
bool prepare_local_pack_sounds(const std::vector<const LocalResourcePack*>& layers,const std::string& stack_sha256,const std::string& visual_root,ResourceProgress&,PackSoundLayerReport&,bool repair=false);
#endif
}
