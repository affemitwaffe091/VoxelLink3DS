#include "pack_sound_layers.hpp"
#include "neutral_audio.hpp"
#include "texture_override.hpp"
#include "pack_sound_definitions.hpp"
#ifdef __3DS__
#include "native_layered_assets.hpp"
#endif
#include <fstream>
#include <sstream>
#include <set>
#include <cstring>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <cerrno>
namespace mc {
namespace {
constexpr size_t pcm_cap=2*1024*1024,header=4+64+64+16,serialized_cap=pcm_cap+65536;
bool hex(const std::string& s){if(s.size()!=64)return false;for(char c:s)if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return false;return true;}
bool legacy_allowed(const std::string& event){if(!nonmusical_sound_event(event))return false;for(size_t i=0;i<official_effect_count;++i)if(event==official_effect_names[i])return true;return false;}
void u32(std::vector<uint8_t>& b,uint32_t v){for(unsigned i=0;i<4;++i)b.push_back(uint8_t(v>>(i*8)));}
uint32_t get32(const uint8_t* b){return uint32_t(b[0])|(uint32_t(b[1])<<8)|(uint32_t(b[2])<<16)|(uint32_t(b[3])<<24);}
bool digest(const uint8_t* b,size_t n,std::string& out){std::istringstream in(std::string(reinterpret_cast<const char*>(b),n));return hash_vft_stream(in,out);}
bool read_file(const std::string& path,std::vector<uint8_t>& out){
    struct stat s{};
#ifdef __3DS__
    if(stat(path.c_str(),&s)!=0)return false;
#else
    if(lstat(path.c_str(),&s)!=0)return false;
#endif
    if(!S_ISREG(s.st_mode)||s.st_size<=0||uint64_t(s.st_size)>serialized_cap)return false;
    std::ifstream in(path,std::ios::binary);if(!in)return false;std::vector<uint8_t> b(size_t(s.st_size));if(!in.read(reinterpret_cast<char*>(b.data()),b.size())||in.peek()!=std::char_traits<char>::eof())return false;out.swap(b);return true;
}
}
bool encode_local_pack_sounds(const std::string& stack,const PackSoundOverlay& source,PackSoundLayerReport& report,std::vector<uint8_t>& out){
    if(!hex(stack)||source.size()>256||report.layers>8||report.unsupported>65536)return false;
    std::vector<uint8_t> payload;uint64_t bytes=0;
    for(auto& row:source){if(!known_local_effect_event(row.first)||row.first.size()>192||row.second.empty()||row.second.size()>official_effect_max_samples)return false;
        bytes+=row.second.size()*2;if(bytes>pcm_cap)return false;payload.push_back(uint8_t(row.first.size()));payload.insert(payload.end(),row.first.begin(),row.first.end());u32(payload,uint32_t(row.second.size()));
        for(int16_t sample:row.second){auto s=uint16_t(sample);payload.push_back(uint8_t(s));payload.push_back(uint8_t(s>>8));}}
    std::vector<uint8_t> body;u32(body,uint32_t(source.size()));u32(body,report.layers);u32(body,report.unsupported);u32(body,uint32_t(bytes));body.insert(body.end(),payload.begin(),payload.end());
    std::string sha;if(!digest(body.data(),body.size(),sha))return false;
    std::vector<uint8_t> next={'V','P','S','2'};next.insert(next.end(),stack.begin(),stack.end());next.insert(next.end(),sha.begin(),sha.end());next.insert(next.end(),body.begin(),body.end());
    report.applied=unsigned(source.size());report.pcm_bytes=bytes;out.swap(next);return true;
}
bool decode_local_pack_sounds(const std::string& stack,const std::vector<uint8_t>& data,PackSoundOverlay& out,PackSoundLayerReport& report){
    if(!hex(stack)||data.size()<header||data.size()>serialized_cap||(std::memcmp(data.data(),"VPS1",4)&&std::memcmp(data.data(),"VPS2",4))||std::memcmp(data.data()+4,stack.data(),64))return false;
    std::string sha;if(!digest(data.data()+132,data.size()-132,sha)||std::memcmp(data.data()+68,sha.data(),64))return false;
    PackSoundLayerReport next;next.applied=get32(data.data()+132);next.layers=get32(data.data()+136);next.unsupported=get32(data.data()+140);next.pcm_bytes=get32(data.data()+144);
    bool legacy=data[3]=='1';
    if(next.applied>(legacy?official_effect_count:256)||next.layers>8||next.unsupported>65536||next.pcm_bytes>pcm_cap)return false;
    size_t off=header;uint64_t sum=0;PackSoundOverlay rows;
    for(unsigned i=0;i<next.applied;++i){if(off>=data.size())return false;unsigned length=data[off++];if(!length||length>192||length>data.size()-off)return false;
        std::string name(reinterpret_cast<const char*>(data.data()+off),length);off+=length;if(!(legacy?legacy_allowed(name):known_local_effect_event(name))||rows.count(name)||data.size()-off<4)return false;
        uint32_t n=get32(data.data()+off);off+=4;if(!n||n>official_effect_max_samples||uint64_t(n)*2>data.size()-off)return false;
        sum+=uint64_t(n)*2;if(sum>pcm_cap)return false;std::vector<int16_t> pcm(n);for(auto& x:pcm){uint16_t v=uint16_t(data[off])|(uint16_t(data[off+1])<<8);off+=2;x=int16_t(v<32768?int(v):int(v)-65536);}rows.emplace(std::move(name),std::move(pcm));}
    if(off!=data.size()||sum!=next.pcm_bytes)return false;
    out.swap(rows);report=next;return true;
}
bool load_local_pack_sounds(const std::string& root,const std::string& stack,PackSoundOverlay& out,PackSoundLayerReport& report){
    if(root.empty()||root.size()>240||root.back()=='/')return false;
    std::vector<uint8_t> b;
    return read_file(root+"/local-pack-sounds.vps",b)&&decode_local_pack_sounds(stack,b,out,report);
}
PackSoundOverlay merge_pack_sound_layers(const PackSoundOverlay& local,const PackSoundOverlay& server){auto result=local;for(auto& row:server)result[row.first]=row.second;return result;}
#ifdef __3DS__
bool prepare_local_pack_sounds(const std::vector<const LocalResourcePack*>& layers,const std::string& stack,const std::string& root,ResourceProgress& progress,PackSoundLayerReport& report,bool repair){
    if(layers.empty()||layers.size()>8||!hex(stack)||root.empty()||root.size()>240||root.back()=='/'||progress.cancel.load())return false;
    std::string actual;if(!native_layer_stack_id(779,layers,actual)||actual!=stack)return false;
    auto path=root+"/local-pack-sounds.vps";struct stat st{};
    PackSoundOverlay existing;std::vector<uint8_t> existing_bytes;if(read_file(path,existing_bytes)&&decode_local_pack_sounds(stack,existing_bytes,existing,report)&&(!repair||existing_bytes[3]=='2'))return true;
    if(stat(path.c_str(),&st)==0){
        if(!repair||!S_ISREG(st.st_mode))return false;
        bool retained=false;
        for(unsigned i=1;i<=8;++i){auto dest=path+".retained-"+std::to_string(i);if(stat(dest.c_str(),&st)!=0&&errno==ENOENT){if(rename(path.c_str(),dest.c_str())!=0)return false;retained=true;break;}}
        if(!retained)return false;
    }else if(errno!=ENOENT)return false;
    PackSoundOverlay result;PackSoundLayerReport next;next.layers=unsigned(layers.size());
    std::set<std::string> used;
    for(auto* layer:layers){if(!layer||progress.cancel.load())return false;PackSoundOverlay overlay;std::set<std::string> paths;
        if(!decode_pack_sounds(*layer,overlay,paths))return false;
        for(auto& row:overlay)result[row.first]=std::move(row.second);
        used.insert(paths.begin(),paths.end());
        uint64_t bytes=0;for(auto& row:result)bytes+=row.second.size()*2;if(bytes>pcm_cap)return false;
    }
    LocalEffectPlan plan;if(!plan_local_effect_definitions(layers,plan))return false;
    for(const auto& event:plan.unavailable)result.erase(event);
    used.insert(plan.definitions.begin(),plan.definitions.end());next.unsupported+=unsigned(plan.unsupported);
    for(auto& row:plan.replacements){if(progress.cancel.load())return false;const LocalResourcePack* provider=nullptr;for(auto it=layers.rbegin();it!=layers.rend();++it)if((*it)->has_asset(row.second)){provider=*it;break;}std::vector<int16_t> pcm;if(!provider||!decode_local_short_pack_sample(*provider,row.second,pcm))return false;result[row.first]=std::move(pcm);used.insert(row.second);uint64_t total=0;for(auto& r:result)total+=r.second.size()*2;if(total>pcm_cap||result.size()>256)return false;}
    for(auto* layer:layers)for(auto& name:layer->paths())if((name.find("/sounds/")!=name.npos||name.find("/sounds.json")!=name.npos)&&!used.count(name))++next.unsupported;
    std::vector<uint8_t> bytes;if(!encode_local_pack_sounds(stack,result,next,bytes)||progress.cancel.load())return false;
    auto stage=path+".part";if(stat(stage.c_str(),&st)==0){if(!repair||!S_ISREG(st.st_mode))return false;bool kept=false;for(unsigned i=1;i<=8;++i){auto dest=stage+".retained-"+std::to_string(i);if(stat(dest.c_str(),&st)!=0&&errno==ENOENT){if(rename(stage.c_str(),dest.c_str())!=0)return false;kept=true;break;}}if(!kept)return false;}else if(errno!=ENOENT)return false;
    int fd=open(stage.c_str(),O_WRONLY|O_CREAT|O_EXCL,0600);if(fd<0)return false;FILE* f=fdopen(fd,"wb");if(!f){close(fd);unlink(stage.c_str());return false;}
    bool ok=std::fwrite(bytes.data(),1,bytes.size(),f)==bytes.size()&&std::fflush(f)==0;if(std::fclose(f)!=0)ok=false;
    if(!ok||progress.cancel.load()||stat(path.c_str(),&st)==0||errno!=ENOENT||rename(stage.c_str(),path.c_str())!=0){unlink(stage.c_str());return false;}
    if(!load_local_pack_sounds(root,stack,existing,report))return false;
    return true;
}
#endif
}
