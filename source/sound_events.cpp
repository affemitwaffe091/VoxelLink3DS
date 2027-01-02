#include "sound_events.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <sstream>
namespace mc {
namespace {
bool identifier(const std::string& s){
    auto sep=s.find(':');if(s.empty()||s.size()>192||sep==s.npos||sep==0||sep+1==s.size()||s.find(':',sep+1)!=s.npos)return false;
    for(char c:s)if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'||c==':'||c=='/'))return false;
    return true;
}
struct Reader {
    const Bytes& d;size_t p=0;
    bool byte(uint8_t& v){if(p>=d.size())return false;v=d[p++];return true;}
    bool var(uint32_t& v){return get_var(d,p,v)==Read::ok;}
    bool be(unsigned n,uint64_t& v){if(n>d.size()-p)return false;v=0;while(n--)v=v<<8|d[p++];return true;}
    bool fl(float& v){uint64_t w;if(!be(4,w))return false;uint32_t bits=uint32_t(w);std::memcpy(&v,&bits,4);return std::isfinite(v);}
    bool str(std::string& s){uint32_t n;if(!var(n)||n>192||n>d.size()-p)return false;s.assign(reinterpret_cast<const char*>(d.data()+p),n);p+=n;return identifier(s);}
    bool done()const{return p==d.size();}
};
struct KnownSound {uint32_t id;const char* event;};
constexpr KnownSound official_sounds[]={
#include "official_sound_registry_779.inc"
};
bool known_sound(const std::string& event){
    return std::any_of(std::begin(official_sounds),std::end(official_sounds),[&](const KnownSound& s){return event==s.event;});
}
bool cue(const std::string& name,AudioCue& c){
    if(name=="minecraft:block.stone.step"||name=="minecraft:block.grass.step"||name=="minecraft:block.wood.step"){c=AudioCue::step;return true;}
    if(name=="minecraft:ui.button.click"||name=="minecraft:entity.item.pickup"){c=AudioCue::select;return true;}
    if(name=="minecraft:entity.player.hurt"){c=AudioCue::deny;return true;}
    if(name=="minecraft:block.stone.break"||name=="minecraft:block.grass.break"||name=="minecraft:block.wood.break"){c=AudioCue::confirm;return true;}
    return false;
}
}
bool decode_sound779(uint32_t id,const Bytes& bytes,SoundEvent779& out){
    if(id!=119&&id!=120)return false;
    SoundEvent779 next;next.entity=id==119;Reader r{bytes};uint32_t holder;
    if(!r.var(holder)||holder>65536)return false;
    if(holder==0){uint8_t fixed;
        next.inline_name=true;if(!r.str(next.name)||!r.byte(fixed)||fixed>1)return false;
        next.fixed_range=fixed!=0;
        if(next.fixed_range&&(!r.fl(next.range)||next.range<=0||next.range>1000000.f))return false;
    }else next.sound_id=holder-1;
    if(!r.var(next.category)||next.category>31)return false;
    if(next.entity){if(!r.var(next.entity_id)||next.entity_id>0x7fffffffu)return false;}
    else for(auto& coord:next.position){
        uint64_t w;if(!r.be(4,w))return false;int32_t signed_w;uint32_t bits=uint32_t(w);std::memcpy(&signed_w,&bits,4);coord=double(signed_w)/8;
        if(std::abs(coord)>30000000)return false;
    }
    if(!r.fl(next.volume)||next.volume<0||next.volume>1024||!r.fl(next.pitch)||next.pitch<0||next.pitch>1024||!r.be(8,next.seed)||!r.done())return false;
    out=std::move(next);return true;
}
bool decode_stop_sound779(const Bytes& bytes,StopSound779& out){
    Reader r{bytes};StopSound779 next;uint8_t flags;
    if(!r.byte(flags)||flags>3)return false;
    next.has_category=flags&1;next.has_name=flags&2;
    if(next.has_category&&(!r.var(next.category)||next.category>31))return false;
    if(next.has_name&&!r.str(next.name))return false;
    if(!r.done())return false;
    out=std::move(next);return true;
}
bool SoundCueRegistry::load(std::istream& in,uint32_t protocol,bool verified){
    ids_.clear();if(!verified)return false;
    std::string text;for(;;){int ch=in.get();if(ch<0)break;if(text.size()>=16384||(ch!=10&&(ch<32||ch>126)))return false;text.push_back(char(ch));}
    if(!in.eof()||in.bad())return false;
    std::istringstream lines(text);std::string line;if(!std::getline(lines,line)||line!="VSE1 "+std::to_string(protocol))return false;
    std::map<uint32_t,std::string> next;
    while(std::getline(lines,line)){
        if(line=="END"){if(std::getline(lines,line))return false;if(protocol==779)for(auto& known:official_sounds)next.emplace(known.id,known.event);ids_.swap(next);return true;}
        if(next.size()>=256)return false;
        auto split=line.find(' ');if(split==line.npos||split==0||split>5)return false;
        uint32_t id=0;for(size_t i=0;i<split;++i){char c=line[i];if(c<'0'||c>'9')return false;id=id*10+unsigned(c-'0');}
        auto name=line.substr(split+1);if(id>=65536||!identifier(name)||!known_sound(name)||!next.emplace(id,name).second)return false;
        if(protocol==779&&!std::any_of(std::begin(official_sounds),std::end(official_sounds),[&](const KnownSound& s){return s.id==id&&name==s.event;}))return false;
    }return false;
}
bool SoundCueRegistry::route(const SoundEvent779& e,const std::array<double,3>& listener,SoundEntityPosition query,void* context,RoutedCue& out,float listener_yaw)const{
    // Music and records categories are never routed to audio.
    if(e.category==1||e.category==2)return false;
    RoutedCue next;next.category=e.category;
    if(e.inline_name)next.name=e.name;
    else{auto it=ids_.find(e.sound_id);if(it==ids_.end())return false;next.name=it->second;}
    next.neutral_available=cue(next.name,next.cue);if(!next.neutral_available&&!known_sound(next.name))return false;
    auto source=e.position;if(e.entity&&(!query||!query(e.entity_id,source,context)))return false;
    double d2=0;for(unsigned i=0;i<3;++i){double d=source[i]-listener[i];if(!std::isfinite(d)||std::abs(d)>60000000)return false;d2+=d*d;}
    const float range=e.fixed_range?e.range:16*std::max(1.f,e.volume);
    if(!std::isfinite(range)||range<=0||!std::isfinite(e.volume)||e.volume<=0||d2>=double(range)*range)return false;
    next.gain=std::clamp(e.volume*(1.f-float(std::sqrt(d2)/range)),0.f,1.f);
    if(next.gain<=0||!std::isfinite(listener_yaw)||!std::isfinite(e.pitch))return false;
    const double dx=source[0]-listener[0],dz=source[2]-listener[2],horizontal=std::hypot(dx,dz);
    const double yaw=listener_yaw*3.14159265358979323846/180.;
    if(horizontal>1e-6)next.pan=float(std::clamp((-std::cos(yaw)*dx-std::sin(yaw)*dz)/horizontal,-1.,1.));
    next.pitch=std::clamp(e.pitch,.5f,2.f);
    out=std::move(next);return true;
}
bool matches_stop(const StopSound779& stop,const RoutedCue& active){
    return (!stop.has_category||stop.category==active.category)&&(!stop.has_name||stop.name==active.name);
}
unsigned SoundOwnerGate::sync(uint64_t generation,bool live,bool paused){
    unsigned silence=(generation!=generation_||!live||paused)?active_:0;
    active_&=~silence;generation_=generation;live_=live;paused_=paused;return silence;
}
void SoundOwnerGate::server_played(RoutedCue cue,unsigned voice){
    if(allows_server()&&voice>0&&voice<cue_voice_count){active_cues_[voice]=std::move(cue);active_|=1u<<voice;}
}
unsigned SoundOwnerGate::stop(const StopSound779& value){
    unsigned mask=0;
    for(unsigned i=1;i<cue_voice_count;++i)if((active_&(1u<<i))&&matches_stop(value,active_cues_[i]))mask|=1u<<i;
    active_&=~mask;return mask;
}
}
