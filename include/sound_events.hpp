#pragma once
#include "wire.hpp"
#include "neutral_audio.hpp"
#include <array>
#include <map>
namespace mc {
struct SoundEvent779 {
    bool entity=false,inline_name=false,fixed_range=false;
    uint32_t sound_id=0,category=0,entity_id=0;
    std::string name;
    std::array<double,3> position{};
    float range=0,volume=0,pitch=0;
    uint64_t seed=0;
};
struct StopSound779 {bool has_category=false,has_name=false;uint32_t category=0;std::string name;};
bool decode_sound779(uint32_t packet_id,const Bytes&,SoundEvent779&);
bool decode_stop_sound779(const Bytes&,StopSound779&);
struct RoutedCue {AudioCue cue=AudioCue::select;float gain=0;uint32_t category=0;std::string name;float pan=0,pitch=1;bool neutral_available=true;};
using SoundEntityPosition=bool(*)(uint32_t,std::array<double,3>&,void*);
class SoundCueRegistry {
    std::map<uint32_t,std::string> ids_;
public:
    bool load(std::istream&,uint32_t protocol,bool verified_matching);
    // Exact official nonmusical event registry; only the original nine have neutral fallbacks.
    // Unknown, music, records, unavailable entity position or out-of-range returns false.
    bool route(const SoundEvent779&,const std::array<double,3>& listener,SoundEntityPosition,void*,RoutedCue&,float listener_yaw=0)const;
};
bool matches_stop(const StopSound779&,const RoutedCue&);
// Per-DSP-voice identity. UI voice 0 is independent of server effects.
class SoundOwnerGate {
    uint64_t generation_=0;bool live_=false,paused_=true;
    unsigned active_=0;
    std::array<RoutedCue,cue_voice_count> active_cues_{};
public:
    // Return a voice mask to mute; retain PCM until DSP completion.
    unsigned sync(uint64_t generation,bool live,bool paused);
    bool allows_server()const{return live_&&!paused_;}
    void server_played(RoutedCue,unsigned voice=1);
    unsigned stop(const StopSound779&);
};
}
