#pragma once
#include <cstddef>
#include <cstdint>
#include <istream>
#include <vector>
namespace mc {
// Original neutral UI/gameplay sound effects, not music or game asset replicas.
enum class AudioCue:uint8_t {select,confirm,deny,step};
constexpr size_t cue_max_samples=2048;
constexpr unsigned cue_voice_count=8; // voice 0 reserved for UI; 1..7 server effects
constexpr size_t local_effect_max_samples=22050; // authorized local PCM at most one second
constexpr size_t official_effect_max_samples=4*22050; // bounded nonmusical decoded effect, at most four seconds
// Explicit local owner-provided short PCM effect. No network or music import.
bool load_local_audio_effect(std::istream&,bool explicitly_authorized,std::vector<int16_t>&);

size_t make_neutral_cue(AudioCue,int16_t* output,size_t capacity) noexcept;
#ifdef __3DS__
// Single owner, explicit start/stop, bounded queue; never blocks simulation.
class NativeCueAudio {
    struct Impl;Impl* p_=nullptr;unsigned volume_=40;
public:
    NativeCueAudio()=default;~NativeCueAudio(){stop();}
    NativeCueAudio(const NativeCueAudio&)=delete;NativeCueAudio& operator=(const NativeCueAudio&)=delete;
    bool start();
    bool play(AudioCue,float spatial_gain=1.f,unsigned voice=0,float pan=0.f,float pitch=1.f);
    bool play_effect(const std::vector<int16_t>&,float spatial_gain=1.f,unsigned voice=0,float pan=0.f,float pitch=1.f);
    int free_server_voice()const;
    unsigned active_server_voices()const;
    void silence_voices(unsigned mask);
    void silence_active(); // mute all; keep buffers alive until complete
    bool set_volume(unsigned percent); // zero = off, do not restart queued output
    void stop();
};
#endif
}
