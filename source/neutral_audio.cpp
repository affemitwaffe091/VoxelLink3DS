#include "neutral_audio.hpp"
#include <algorithm>
#include <cstring>
#include <cmath>
#include <cstdio>
#ifdef __3DS__
#include <3ds.h>
#include <new>
#endif
namespace mc {
size_t make_neutral_cue(AudioCue cue,int16_t* out,size_t cap) noexcept{
    unsigned count=0,period=0,amplitude=0;
    switch(cue){
      case AudioCue::select:count=512;period=31;amplitude=1800;break;
      case AudioCue::confirm:count=1024;period=23;amplitude=2100;break;
      case AudioCue::deny:count=1024;period=79;amplitude=1700;break;
      case AudioCue::step:count=768;period=61;amplitude=900;break;
      default:return 0;
    }
    if(!out||cap<count)return 0;
    for(unsigned i=0;i<count;++i){
        // Original short triangular cue with independent attack/release envelope.
        const int phase=int(i%period),half=int(period/2);
        int tri=phase<half?phase*4-half*2:(int(period)-phase)*4-half*2;
        const int envelope=int(std::min({i,count-1-i,64u}));
        out[i]=int16_t((std::clamp(tri,-int(period),int(period))*int(amplitude)*envelope)/(int(period)*64));
    }return count;
}
bool load_local_audio_effect(std::istream& in,bool authorized,std::vector<int16_t>& out){
    if(!authorized)return false;
    auto read=[&](uint8_t* d,size_t n){return bool(in.read(reinterpret_cast<char*>(d),n));};
    auto u16=[](const uint8_t* d){return uint16_t(d[0]|(uint16_t(d[1])<<8));};
    auto u32=[&](const uint8_t* d){return uint32_t(u16(d))|(uint32_t(u16(d+2))<<16);};
    uint8_t head[12];if(!read(head,12)||std::memcmp(head,"RIFF",4)||std::memcmp(head+8,"WAVE",4))return false;
    uint32_t size=u32(head+4);if(size<4||size>64u*1024u)return false;
    size_t left=size-4;bool fmt=false,data=false;std::vector<int16_t> result;
    while(left){
        uint8_t ch[8];if(left<8||!read(ch,8))return false;left-=8;
        uint32_t n=u32(ch+4);if(n>left||size_t(n)+size_t(n&1)>left)return false;
        if(!std::memcmp(ch,"fmt ",4)){
            uint8_t f[16];if(fmt||n!=16||!read(f,16)||u16(f)!=1||u16(f+2)!=1||u32(f+4)!=22050||u32(f+8)!=44100||u16(f+12)!=2||u16(f+14)!=16)return false;
            fmt=true;
        }else if(!std::memcmp(ch,"data",4)){
            if(!fmt||data||n==0||n%2||n/2>local_effect_max_samples)return false;
            result.resize(n/2);
            for(auto& sample:result){uint8_t f[2];if(!read(f,2))return false;uint16_t v=u16(f);sample=int16_t(v<32768?int(v):int(v)-65536);}
            data=true;
        }else return false; // no opaque metadata or additional content accepted
        if(n&1){uint8_t pad;if(!read(&pad,1)||pad)return false;}
        left-=size_t(n)+(n&1);
    }
    if(!fmt||!data||in.get()!=std::char_traits<char>::eof()||in.bad())return false;
    out.swap(result);return true;
}
#ifdef __3DS__
struct NativeCueAudio::Impl {
    struct Voice {int16_t* samples=nullptr;ndspWaveBuf wave{};float gain=0.f,pan=0.f;};
    Voice voices[cue_voice_count]{};
    static bool busy(const Voice& v){return v.wave.status==NDSP_WBUF_QUEUED||v.wave.status==NDSP_WBUF_PLAYING;}
};

bool NativeCueAudio::start(){
    if(p_)return true;
    // Stock NDSP accesses this mapped data window during initialization.
    // Reject a missing or read-only mapping before calling the SDK.
    constexpr u32 dsp_data_begin=0x1ff00000;
    constexpr u32 dsp_data_end=0x1ff80000;
    MemInfo memory{};
    PageInfo page{};
    for(u32 at=dsp_data_begin;at<dsp_data_end;){
        const Result result=svcQueryMemory(&memory,&page,at);
        const uint64_t end=uint64_t(memory.base_addr)+memory.size;
        if(R_FAILED(result)||memory.base_addr>at||end<=at||
           (memory.perm&MEMPERM_READWRITE)!=MEMPERM_READWRITE){
            if(auto* f=std::fopen("sdmc:/voxellink-audio-diagnostic.txt","w")){
                std::fprintf(f,"DSP map: rc=%08lx address=%08lx base=%08lx size=%08lx perm=%lx state=%lx\n",
                    (unsigned long)result,(unsigned long)at,(unsigned long)memory.base_addr,(unsigned long)memory.size,
                    (unsigned long)memory.perm,(unsigned long)memory.state);std::fclose(f);}
            return false;
        }
        at=u32(std::min<uint64_t>(end,dsp_data_end));
    }

    auto* p=new(std::nothrow) Impl{};
    if(!p)return false;
    for(auto& v:p->voices){
        v.samples=static_cast<int16_t*>(linearAlloc(official_effect_max_samples*sizeof(int16_t)));
        if(!v.samples){for(auto& w:p->voices)if(w.samples)linearFree(w.samples);delete p;return false;}
    }

    ndspUseComponent(nullptr,0,0,0);
    const Result init_result=ndspInit();
    if(R_FAILED(init_result)){
        if(auto* f=std::fopen("sdmc:/voxellink-audio-diagnostic.txt","w")){
            std::fprintf(f,"ndspInit: %08lx\n",(unsigned long)init_result);std::fclose(f);}
        for(auto& v:p->voices)linearFree(v.samples);
        delete p;
        return false;
    }
    ndspSetOutputMode(NDSP_OUTPUT_STEREO);
    for(unsigned i=0;i<cue_voice_count;++i){
        ndspChnReset(i);ndspChnSetInterp(i,NDSP_INTERP_LINEAR);
        ndspChnSetRate(i,22050.f);ndspChnSetFormat(i,NDSP_FORMAT_MONO_PCM16);
    }
    p_=p;set_volume(volume_);return true;
}
namespace {
bool voice_args(float gain,float pan,float pitch,unsigned voice){
    return voice<cue_voice_count&&std::isfinite(gain)&&gain>0&&gain<=1&&std::isfinite(pan)&&std::abs(pan)<=1&&std::isfinite(pitch)&&pitch>=.5f&&pitch<=2.f;
}
}
bool NativeCueAudio::play(AudioCue cue,float spatial_gain,unsigned voice,float pan,float pitch){
    if(!p_||!volume_||!voice_args(spatial_gain,pan,pitch,voice))return false;
    auto& v=p_->voices[voice];if(Impl::busy(v))return false;
    auto n=make_neutral_cue(cue,v.samples,cue_max_samples);if(!n)return false;
    v.gain=spatial_gain;v.pan=pan;set_volume(volume_);ndspChnSetRate(voice,22050.f*pitch);
    DSP_FlushDataCache(v.samples,n*sizeof(int16_t));v.wave={};v.wave.data_vaddr=v.samples;v.wave.nsamples=n;ndspChnWaveBufAdd(voice,&v.wave);return true;
}
bool NativeCueAudio::play_effect(const std::vector<int16_t>& pcm,float spatial_gain,unsigned voice,float pan,float pitch){
    if(!p_||!volume_||!voice_args(spatial_gain,pan,pitch,voice)||pcm.empty()||pcm.size()>official_effect_max_samples)return false;
    auto& v=p_->voices[voice];if(Impl::busy(v))return false;
    v.gain=spatial_gain;v.pan=pan;set_volume(volume_);ndspChnSetRate(voice,22050.f*pitch);
    std::copy(pcm.begin(),pcm.end(),v.samples);DSP_FlushDataCache(v.samples,pcm.size()*sizeof(int16_t));
    v.wave={};v.wave.data_vaddr=v.samples;v.wave.nsamples=pcm.size();ndspChnWaveBufAdd(voice,&v.wave);return true;
}
int NativeCueAudio::free_server_voice()const{
    if(p_)for(unsigned i=1;i<cue_voice_count;++i)if(!Impl::busy(p_->voices[i]))return int(i);
    return -1;
}
unsigned NativeCueAudio::active_server_voices()const{
    unsigned n=0;if(p_)for(unsigned i=1;i<cue_voice_count;++i)if(Impl::busy(p_->voices[i])&&p_->voices[i].gain>0)++n;
    return n;
}
bool NativeCueAudio::set_volume(unsigned percent){
    if(percent>100)return false;
    volume_=percent;
    if(p_)for(unsigned i=0;i<cue_voice_count;++i){
        const auto& voice=p_->voices[i];float v=(percent/100.f)*voice.gain;
        float mix[12]={v*(1.f-std::max(0.f,voice.pan)),v*(1.f+std::min(0.f,voice.pan))};
        ndspChnSetMix(i,mix);
    }
    return true;
}
void NativeCueAudio::silence_voices(unsigned mask){
    if(p_&&mask){for(unsigned i=0;i<cue_voice_count;++i)if(mask&(1u<<i))p_->voices[i].gain=0;set_volume(volume_);}
}
void NativeCueAudio::silence_active(){silence_voices((1u<<cue_voice_count)-1u);}
void NativeCueAudio::stop(){
    if(!p_)return;
    for(unsigned i=0;i<cue_voice_count;++i)ndspChnWaveBufClear(i);
    ndspExit();for(auto& v:p_->voices)linearFree(v.samples);delete p_;p_=nullptr;
}
#endif
}
