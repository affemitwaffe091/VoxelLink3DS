#include "neutral_audio.hpp"
#include <array>
#include <cassert>
#include <cstdio>
int main(){
 std::array<int16_t,mc::cue_max_samples> pcm{};
 for(auto cue:{mc::AudioCue::select,mc::AudioCue::confirm,mc::AudioCue::deny,mc::AudioCue::step}){
   auto n=mc::make_neutral_cue(cue,pcm.data(),pcm.size());assert(n>0&&n<=pcm.size()&&pcm[0]==0&&pcm[n-1]==0);
   bool sound=false;for(size_t i=0;i<n;++i){assert(pcm[i]>=-2200&&pcm[i]<=2200);sound|=pcm[i]!=0;}assert(sound);
 }
 pcm[0]=42;assert(mc::make_neutral_cue(mc::AudioCue::step,pcm.data(),1)==0&&pcm[0]==42);
 std::puts("Original neutral short PCM cues bounded amplitude, no write on insufficient buffer PASS");
}
