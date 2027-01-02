#include "sound_effect_catalog.hpp"
#include <cassert>
#include <cstdio>
#include <set>
using namespace mc;
int main(int argc,char** argv){
    const std::string defs=R"({"block.stone.step":{"sounds":["step/a",{"name":"step/b","weight":3,"pitch":0.8}]},"entity.test.step":{"sounds":[{"name":"block.stone.step","type":"event","volume":0.5}]},"music.test":{"sounds":["step/a"]},"block.note_block.test":{"sounds":["step/a"]},"block.bad":{"sounds":["music/song","step/../music/song",{"name":"step/a","stream":true}]},"block.loop":{"sounds":[{"name":"block.loop","type":"event"}]}})";
    const std::string index=R"({"objects":{"minecraft/sounds/step/a.ogg":{"hash":"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa","size":100},"minecraft/sounds/step/b.ogg":{"hash":"bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb","size":100},"minecraft/sounds/music/song.ogg":{"hash":"cccccccccccccccccccccccccccccccccccccccc","size":44}}})";
    SoundEffectCatalog c;EffectCatalogReport report;assert(c.parse(defs,index,report));assert(report.events==2&&report.files==2&&report.total_bytes==200);
    unsigned a=0,b=0;EffectSelection e;for(unsigned i=0;i<4096;++i){assert(c.select("minecraft:entity.test.step",i,e)&&e.volume==.5f);if(e.effect->sha1[0]=='a')++a;else {++b;assert(e.pitch==.8f);}}assert(a>900&&a<1200&&b>2890&&b<3200);assert(!c.select("minecraft:music.test",0,e));assert(!c.select("minecraft:block.bad",0,e));assert(!c.select("minecraft:block.loop",0,e));assert(c.install_plan(1,100).size()==1&&c.install_plan(2,199).size()==1&&c.install_plan(2,200).size()==2);
    puts("Neutral weighted alias, invalid/stream/music/cycle exclusion and install budget PASS");
    if(argc==3){assert(c.load_official(argv[1],argv[2],report));std::set<std::string> steps;for(unsigned i=0;i<128;++i){assert(c.select("minecraft:block.stone.step",i,e));steps.insert(e.effect->sha1);}assert(steps.size()==6);assert(!c.select("minecraft:music_disc.13",5,e)&&!c.select("minecraft:block.note_block.banjo",5,e));auto plan=c.install_plan(8192,UINT64_MAX);assert(plan.size()==report.files);uint64_t total=0;for(auto& file:plan){total+=file.bytes;assert(file.object.find("music")==std::string::npos&&file.object.find("records/")==std::string::npos&&file.object.find("/note/")==std::string::npos);}assert(total==report.total_bytes);printf("Exact official metadata: %u nonmusical events, %u unique effects (%llu bytes), %u excluded events and %u choices, %zu stone-step variants\n",report.events,report.files,(unsigned long long)report.total_bytes,report.excluded_events,report.excluded_choices,steps.size());}
}
