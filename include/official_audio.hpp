#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <memory>
#include "resource_pack_local.hpp"
#include "resource_download.hpp"
namespace mc {
using PackSoundOverlay=std::map<std::string,std::vector<int16_t>>;
#ifdef __3DS__
// Only the exact downloaded, hash-verified short effects; no music.
// PCM is cached on the main owner thread at startup or after download.
// Exact asset-index paths for the selected short vanilla events.
bool decode_pack_sounds(const LocalResourcePack&,PackSoundOverlay&,std::set<std::string>&);
bool decode_local_short_pack_sample(const LocalResourcePack&,const std::string& path,std::vector<int16_t>&);
class OfficialAudio {
    std::array<std::vector<int16_t>,official_effect_count> effects_{};
    PackSoundOverlay overlay_;
    struct Extended;std::unique_ptr<Extended> extended_;
    void start_extended(const std::string& root);
public:
    OfficialAudio();~OfficialAudio();
    OfficialAudio(const OfficialAudio&)=delete;OfficialAudio& operator=(const OfficialAudio&)=delete;
    unsigned load(const std::string& root);
    void set_overlay(PackSoundOverlay overlay){overlay_=std::move(overlay);}
    const std::vector<int16_t>* find_override(const std::string& event)const;
    const std::vector<int16_t>* find(const std::string& event)const;
    // Main owner only. Never SD read/decode/network in sound callback. A miss
    // queues bounded local decode and uses prior selected short fallback if any.
    const std::vector<int16_t>* find_weighted(const std::string& event,uint64_t seed,float& volume,float& pitch);
    void preload_extended();
    void stop_extended();
    unsigned extended_cached()const;
};
#endif
}
