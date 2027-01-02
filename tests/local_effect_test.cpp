#include "neutral_audio.hpp"
#include <cassert>
#include <sstream>
#include <cstdio>
static void le(std::string& s,uint32_t v,unsigned n){for(unsigned i=0;i<n;++i)s.push_back(char(v>>(8*i)));}
int main(){
 std::string wav="RIFF";le(wav,40,4);wav+="WAVEfmt ";le(wav,16,4);le(wav,1,2);le(wav,1,2);le(wav,22050,4);le(wav,44100,4);le(wav,2,2);le(wav,16,2);wav+="data";le(wav,4,4);le(wav,32767,2);le(wav,32768,2);
 std::vector<int16_t> samples{42};
 std::istringstream denied(wav);assert(!mc::load_local_audio_effect(denied,false,samples)&&samples[0]==42);
 std::istringstream in(wav);assert(mc::load_local_audio_effect(in,true,samples)&&samples.size()==2&&samples[0]==32767&&samples[1]==-32768);
 for(size_t n=0;n<wav.size();++n){std::istringstream bad(wav.substr(0,n));assert(!mc::load_local_audio_effect(bad,true,samples)&&samples.size()==2);}
 std::istringstream trailing(wav+"x");assert(!mc::load_local_audio_effect(trailing,true,samples));
 auto bad=wav;bad[22]=2;std::istringstream stereo(bad);assert(!mc::load_local_audio_effect(stereo,true,samples));
 std::puts("Explicit local mono PCM16 short WAV import: exact signed values, truncated/oversize/unsupported data rejected PASS");
}
