#include "official_audio.hpp"
#ifdef __3DS__
#include "resource_download.hpp"
#include "sound_effect_catalog.hpp"
#include <3ds.h>
#include <deque>
#include <atomic>
#include <new>
#include <sys/stat.h>
#include "neutral_audio.hpp"
#include <tremor/ivorbisfile.h>
#include <cstdio>
#include <algorithm>
#include <cstring>
namespace mc {
namespace {
bool decode_open(OggVorbis_File& vf,std::vector<int16_t>& out){
    auto* info=ov_info(&vf,0);const auto frames=ov_pcm_total(&vf,0);
    if(ov_streams(&vf)!=1||!info||info->rate<8000||info->rate>48000||(info->channels!=1&&info->channels!=2)||frames<=0||frames>4*info->rate){
        ov_clear(&vf);return false;
    }
    const unsigned channels=unsigned(info->channels),rate=unsigned(info->rate);
    std::vector<int16_t> pcm(size_t(frames)*channels);
    size_t read=0;bool ok=true;int stream=0;
    while(read<pcm.size()*sizeof(int16_t)){
        size_t remain=pcm.size()*sizeof(int16_t)-read;
        long n=ov_read(&vf,reinterpret_cast<char*>(pcm.data())+read,int(std::min<size_t>(remain,8192)),&stream);
        if(n<=0||stream!=0||size_t(n)>remain){ok=false;break;}
        read+=size_t(n);
    }
    ov_clear(&vf);if(!ok||read!=pcm.size()*sizeof(int16_t))return false;
    const size_t count=size_t(frames)*22050/rate;
    if(!count||count>official_effect_max_samples)return false;
    std::vector<int16_t> result(count);
    auto mono=[&](size_t i)->int32_t{return channels==1?pcm[i]:(int32_t(pcm[i*2])+pcm[i*2+1])/2;};
    for(size_t i=0;i<count;++i){
        const uint64_t phase=uint64_t(i)*rate;const size_t index=size_t(phase/22050);
        const int32_t frac=int32_t(phase%22050);
        const int32_t a=mono(index),b=mono(std::min(index+1,size_t(frames-1)));
        result[i]=int16_t((a*(22050-frac)+b*frac)/22050);
    }
    out.swap(result);return true;
}
bool decode(const std::string& path,std::vector<int16_t>& out){
    FILE* f=std::fopen(path.c_str(),"rb");if(!f)return false;
    OggVorbis_File vf{};
    if(ov_open(f,&vf,nullptr,0)<0){std::fclose(f);return false;}
    return decode_open(vf,out);
}
struct MemoryOgg {const std::vector<uint8_t>& data;size_t pos=0;};
size_t mem_read(void* dest,size_t size,size_t n,void* context){
    auto& m=*static_cast<MemoryOgg*>(context);if(!size)return 0;
    n=std::min(n,(m.data.size()-m.pos)/size);const size_t bytes=n*size;
    if(bytes)std::memcpy(dest,m.data.data()+m.pos,bytes);
    m.pos+=bytes;return n;
}
int mem_seek(void* context,ogg_int64_t offset,int whence){
    auto& m=*static_cast<MemoryOgg*>(context);
    const int64_t base=whence==SEEK_SET?0:whence==SEEK_CUR?int64_t(m.pos):whence==SEEK_END?int64_t(m.data.size()):-1;
    if(base<0||offset< -base||offset>int64_t(m.data.size())-base)return -1;
    m.pos=size_t(base+offset);return 0;
}
long mem_tell(void* context){return long(static_cast<MemoryOgg*>(context)->pos);}
bool decode_memory(const std::vector<uint8_t>& data,std::vector<int16_t>& out){
    if(data.empty()||data.size()>256*1024)return false;
    MemoryOgg source{data};OggVorbis_File vf{};
    ov_callbacks callbacks{mem_read,mem_seek,nullptr,mem_tell};
    if(ov_open_callbacks(&source,&vf,nullptr,0,callbacks)<0)return false;
    return decode_open(vf,out);
}
}
bool decode_local_short_pack_sample(const LocalResourcePack& pack,const std::string& path,std::vector<int16_t>& out){std::vector<uint8_t> b;return pack.read_asset(path,b,256*1024)&&decode_memory(b,out);}
bool decode_pack_sounds(const LocalResourcePack& pack,PackSoundOverlay& out,std::set<std::string>& supported){
    PackSoundOverlay next;std::set<std::string> names;
    for(size_t i=0;i<official_effect_count;++i){
        const auto* path=official_effect_paths[i];if(!pack.has_asset(path))continue;
        std::vector<uint8_t> data;std::vector<int16_t> pcm;
        if(!pack.read_asset(path,data)||!decode_memory(data,pcm))return false;
        next.emplace(official_effect_names[i],std::move(pcm));names.emplace(path);
    }
    out=std::move(next);supported=std::move(names);return true;
}
unsigned OfficialAudio::load(const std::string& root){
    unsigned count=0;
    for(unsigned i=0;i<effects_.size();++i){
        const auto path=root+"/"+official_effects[i].name;
        std::vector<int16_t> next;
        if(verify_resource_file(path,official_effects[i])&&decode(path,next))++count;
        effects_[i].swap(next);
    }
    start_extended(root);
    return count;
}
const std::vector<int16_t>* OfficialAudio::find_override(const std::string& event)const{
    auto i=overlay_.find(event);return i==overlay_.end()?nullptr:&i->second;
}
const std::vector<int16_t>* OfficialAudio::find(const std::string& event)const{
    if(auto* pcm=find_override(event))return pcm;
    for(unsigned i=0;i<effects_.size();++i)if(event==official_effect_names[i]&&!effects_[i].empty())return &effects_[i];
    return nullptr;
}
struct OfficialAudio::Extended {
    struct Entry {std::string hash;std::vector<int16_t> pcm;uint64_t use=0;};
    std::string root;SoundEffectCatalog catalog;EffectCatalogReport report;
    std::atomic<bool> ready{false},stopping{false};
    Thread thread=nullptr;LightLock mutex{};LightEvent wake{};
    std::deque<IndexedEffect> requests;std::deque<Entry> completed;
    std::set<std::string> pending,unavailable; // main-owner only, max catalog files
    std::vector<Entry> cache;size_t cache_bytes=0;uint64_t clock=0;
    static constexpr unsigned queue_cap=16,cache_cap=24;
    static constexpr size_t memory_cap=2*1024*1024;
    explicit Extended(std::string path):root(std::move(path)){LightLock_Init(&mutex);LightEvent_Init(&wake,RESET_ONESHOT);}
    ~Extended(){stopping.store(true);LightEvent_Signal(&wake);if(thread){threadJoin(thread,U64_MAX);threadFree(thread);}}
    static void entry(void* arg){static_cast<Extended*>(arg)->run();}
    void run(){
        if(!catalog.load_official(root+"/"+official_sound_definitions.name,root+"/"+official_resources[1].name,report))return;
        ready.store(true);
        while(!stopping.load()){
            IndexedEffect request;LightLock_Lock(&mutex);
            if(!requests.empty()){request=std::move(requests.front());requests.pop_front();}
            LightLock_Unlock(&mutex);
            if(request.sha1.empty()){LightEvent_Wait(&wake);continue;}
            Entry result;result.hash=request.sha1;const auto path=root+"/sound-effects/"+request.filename;
            if(verify_resource_file(path,request.artifact()))decode(path,result.pcm);
            if(stopping.load())break;
            LightLock_Lock(&mutex);completed.push_back(std::move(result));LightLock_Unlock(&mutex);
        }
    }
    void drain(){
        std::deque<Entry> results;LightLock_Lock(&mutex);results.swap(completed);LightLock_Unlock(&mutex);
        for(auto& row:results){pending.erase(row.hash);if(row.pcm.empty()){unavailable.insert(row.hash);continue;}
            const size_t bytes=row.pcm.size()*sizeof(int16_t);
            while(!cache.empty()&&(cache.size()>=cache_cap||cache_bytes+bytes>memory_cap)){
                auto old=std::min_element(cache.begin(),cache.end(),[](const Entry& a,const Entry& b){return a.use<b.use;});cache_bytes-=old->pcm.size()*sizeof(int16_t);cache.erase(old);}
            row.use=++clock;cache_bytes+=bytes;cache.push_back(std::move(row));
        }
    }
    const std::vector<int16_t>* lookup(const IndexedEffect& file){
        for(auto& cached:cache)if(cached.hash==file.sha1){cached.use=++clock;return &cached.pcm;}
        if(pending.size()>=queue_cap||pending.count(file.sha1)||unavailable.count(file.sha1))return nullptr;
        pending.insert(file.sha1);LightLock_Lock(&mutex);requests.push_back(file);LightLock_Unlock(&mutex);LightEvent_Signal(&wake);return nullptr;
    }
};
OfficialAudio::OfficialAudio()=default;
OfficialAudio::~OfficialAudio(){stop_extended();}
void OfficialAudio::stop_extended(){extended_.reset();}
void OfficialAudio::start_extended(const std::string& root){
    extended_.reset();struct stat info{};
    if(stat((root+"/"+official_sound_definitions.name).c_str(),&info)!=0||!S_ISREG(info.st_mode))return;
    std::unique_ptr<Extended> next(new(std::nothrow) Extended(root));if(!next)return;
    next->thread=threadCreate(Extended::entry,next.get(),64*1024,0x33,0,false);
    if(next->thread)extended_=std::move(next);
}
const std::vector<int16_t>* OfficialAudio::find_weighted(const std::string& event,uint64_t seed,float& volume,float& pitch){
    volume=1;pitch=1;
    if(auto* value=find_override(event))return value;
    if(extended_&&extended_->ready.load()){
        extended_->drain();EffectSelection selected;
        if(extended_->catalog.select(event,seed,selected)&&selected.effect){
            if(auto* pcm=extended_->lookup(*selected.effect)){volume=selected.volume;pitch=selected.pitch;return pcm;}
        }
    }
    return find(event);
}
void OfficialAudio::preload_extended(){
    if(!extended_||!extended_->ready.load())return;
    extended_->drain();
    // Prime the most common sample choices once, while in menus; requests
    // still execute exclusively on the bounded local decoder worker.
    if(extended_->clock||!extended_->pending.empty()||!extended_->unavailable.empty())return;
    for(auto& file:extended_->catalog.install_plan(16,2*1024*1024))extended_->lookup(file);
}
unsigned OfficialAudio::extended_cached()const{return extended_?unsigned(extended_->cache.size()):0;}

}
#endif
